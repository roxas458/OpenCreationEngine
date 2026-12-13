// SPDX-License-Identifier: GPL-3.0-or-later
//! Read-only gameplay record views over the existing converter archive.
use rusqlite::{Connection,OpenFlags,OptionalExtension,params};
use shared::records::ArchivedRecordData;
use std::{collections::{BTreeMap,BTreeSet},path::Path};
type Result<T>=std::result::Result<T,String>;
fn err(e:impl std::fmt::Display)->String{e.to_string()}
pub struct Record{pub kind:String,pub data:ArchivedRecordData}
impl Record{
    pub fn fields<'a>(&'a self,tag:&'a [u8;4])->impl Iterator<Item=&'a [u8]>+'a{
        self.data.subrecords.iter().filter(move |s|&s.tag==tag).map(|s|s.data.as_slice())
    }
    pub fn editor(&self)->String{
        self.fields(b"EDID").next().map(|b|String::from_utf8_lossy(b.split(|x|*x==0).next().unwrap_or(&[])).chars().take(160).collect()).unwrap_or_default()
    }
    pub fn stages(&self)->Result<BTreeSet<u16>>{
        if self.kind!="QUST"{return Err("not a QUST record".into())}
        self.fields(b"INDX").map(|b|{
            if b.len()!=4{return Err("invalid QUST INDX".into())}
            Ok(u16::from_le_bytes([b[0],b[1]]))
        }).collect()
    }
    pub fn links(&self,tag:&[u8;4])->Result<Vec<u32>>{
        self.fields(tag).map(|b|b.try_into().map(u32::from_le_bytes).map_err(|_|"invalid FormID field".to_owned())).collect()
    }
    pub fn direct_inventory(&self)->Result<BTreeMap<u32,i64>>{
        if self.kind!="NPC_"&&self.kind!="CONT"{return Err("not an NPC or container base".into())}
        if self.kind=="NPC_"{
            let acbs=self.fields(b"ACBS").next().ok_or("missing NPC ACBS")?;
            if acbs.len()!=24{return Err("invalid ACBS".into())}
            if u16::from_le_bytes([acbs[18],acbs[19]])&256!=0{return Err("template inventory not resolved".into())}
        }
        let mut items=BTreeMap::<u32,i64>::new();
        for b in self.fields(b"CNTO"){
            if b.len()!=8{return Err("invalid CNTO".into())}
            let item=u32::from_le_bytes(b[0..4].try_into().unwrap());
            let n=i32::from_le_bytes(b[4..8].try_into().unwrap());
            if item==0||n<=0{return Err("invalid inventory entry".into())}
            let count=items.entry(item).or_default();
            *count=count.checked_add(i64::from(n)).ok_or("inventory overflow")?;
            if *count>i64::from(i32::MAX)||items.len()>4096{return Err("inventory limit".into())}
        }
        Ok(items)
    }
}
pub struct Catalog(Connection);
impl Catalog{
    pub fn open(path:&Path)->Result<Self>{
        let db=Connection::open_with_flags(path,OpenFlags::SQLITE_OPEN_READ_ONLY).map_err(err)?;
        let version:i64=db.query_row("SELECT version FROM schema_info",[],|r|r.get(0)).map_err(err)?;
        if version!=9{return Err("expected world schema 9".into())}
        Ok(Self(db))
    }
    pub fn record(&self,id:u32)->Result<Record>{
        let row:Option<(String,Vec<u8>)>=self.0.query_row(
            "SELECT record_type,data FROM records WHERE form_id=?1 AND length(data)<=16777216",[id],|r|Ok((r.get(0)?,r.get(1)?)))
            .optional().map_err(err)?;
        let (kind,bytes)=row.ok_or_else(||format!("record {id:08X} missing or oversized"))?;
        let mut aligned=rkyv::util::AlignedVec::<16>::new();
        aligned.extend_from_slice(&bytes);
        let data=rkyv::from_bytes::<ArchivedRecordData,rkyv::rancor::Error>(&aligned).map_err(err)?;
        Ok(Record{kind,data})
    }
    pub fn list(&self,kind:&str,after:u32)->Result<Vec<u32>>{
        if !matches!(kind,"QUST"|"DIAL"|"INFO"|"PACK"|"NPC_"|"CONT"|"ACTI"){return Err("unsupported record family".into())}
        let mut s=self.0.prepare("SELECT form_id FROM records WHERE record_type=?1 AND form_id>?2 ORDER BY form_id LIMIT 32").map_err(err)?;
        let rows=s.query_map(params![kind,after],|r|r.get::<_,u32>(0)).map_err(err)?;
        rows.collect::<rusqlite::Result<Vec<_>>>().map_err(err)
    }
    pub fn reference_base(&self,reference:u32)->Result<u32>{
        self.0.query_row("SELECT base_form_id FROM \"references\" WHERE id=?1",[reference],|r|r.get(0)).map_err(err)
    }
    pub fn inventory(&self,reference:u32)->Result<BTreeMap<u32,i64>>{
        let entries=self.record(self.reference_base(reference)?)?.direct_inventory()?;
        // Never silently roll a leveled item list or treat a missing record as an item.
        for item in entries.keys(){
            let kind:String=self.0.query_row("SELECT record_type FROM records WHERE form_id=?1",[item],|r|r.get(0)).map_err(err)?;
            if !matches!(kind.as_str(),"ALCH"|"AMMO"|"ARMO"|"BOOK"|"INGR"|"KEYM"|"LIGH"|"MISC"|"SCRL"|"SLGM"|"WEAP"|"APPA"){
                return Err(format!("unresolved inventory item {item:08X} ({kind})"))
            }
        }
        Ok(entries)
    }
}
#[cfg(test)]
mod tests{
    use super::*;
    use shared::records::ArchivedSubRecord;
    fn record(kind:&str,fields:Vec<([u8;4],Vec<u8>)>)->Record{
        Record{kind:kind.into(),data:ArchivedRecordData{subrecords:fields.into_iter().map(|(tag,data)|ArchivedSubRecord{tag,data}).collect()}}
    }
    #[test]fn stages_are_unique_and_checked(){
        let q=record("QUST",vec![(*b"INDX",vec![10,0,0,0]),(*b"INDX",vec![10,0,0,0]),(*b"INDX",vec![20,0,0,0])]);
        assert_eq!(q.stages().unwrap().into_iter().collect::<Vec<_>>(),vec![10,20]);
        assert!(record("QUST",vec![(*b"INDX",vec![0])]).stages().is_err());
    }
    #[test]fn inventory_aggregates_and_rejects_templates(){
        let c=record("CONT",vec![(*b"CNTO",vec![1,0,0,0,2,0,0,0]),(*b"CNTO",vec![1,0,0,0,3,0,0,0])]);
        assert_eq!(c.direct_inventory().unwrap()[&1],5);
        let mut a=vec![0;24];a[19]=1;
        assert!(record("NPC_",vec![(*b"ACBS",a)]).direct_inventory().is_err());
        assert!(record("CONT",vec![(*b"CNTO",vec![1,0,0,0,255,255,255,255])]).direct_inventory().is_err());
    }
    #[test]fn links_are_checked(){
        assert_eq!(record("INFO",vec![(*b"TPIC",vec![60,0,0,0])]).links(b"TPIC").unwrap(),vec![60]);
        assert!(record("INFO",vec![(*b"TPIC",vec![1])]).links(b"TPIC").is_err());
    }
}
