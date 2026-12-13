// SPDX-License-Identifier: GPL-3.0-or-later
fn decode(bytes: &[u8], header: u32) -> u64 {
    let tag: &[u8] = match header {
        16 => b"TES3",
        20 | 24 => b"TES4",
        _ => return 3u64 << 32,
    };
    if bytes.len() < header as usize { return 2u64 << 32; }
    if &bytes[..4] != tag { return 1u64 << 32; }
    u32::from_le_bytes([bytes[4], bytes[5], bytes[6], bytes[7]]) as u64
}
#[no_mangle]
pub extern "C" fn oce_abi_version() -> u32 { 1 }
/// # Safety
/// Caller must supply a readable buffer of size bytes for the duration of this call.
#[no_mangle]
pub unsafe extern "C" fn oce_plugin_header(bytes: *const u8, size: u32, header: u32) -> u64 {
    if !matches!(header, 16 | 20 | 24) { return 3u64 << 32; }
    if bytes.is_null() || size < header { return 2u64 << 32; }
    // SAFETY: caller provides a readable buffer; only the fixed header is read.
    decode(unsafe { std::slice::from_raw_parts(bytes, header as usize) }, header)
}
#[cfg(test)]
mod tests {
    use super::*;
    #[test] fn headers() {
        for h in [16,20,24] {
            let mut b = [0u8;24];
            b[..4].copy_from_slice(if h==16 {b"TES3"} else {b"TES4"});
            b[4..8].copy_from_slice(&0x01020304u32.to_le_bytes());
            assert_eq!(decode(&b,h),0x01020304);
            assert_eq!(decode(&b[..h as usize-1],h),2u64<<32);
            b[0]=0;
            assert_eq!(decode(&b,h),1u64<<32);
        }
        assert_eq!(decode(&[],0),3u64<<32);
        assert_eq!(unsafe { oce_plugin_header(std::ptr::null(),24,24) },2u64<<32);
    }
}
