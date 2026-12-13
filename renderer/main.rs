// SPDX-License-Identifier: GPL-3.0-or-later
//! OpenCreationEngine's entry point for the imported Bevy/wgpu renderer.
//! Reuse the actual upstream engine::run, not a second renderer implementation.
use color_eyre::eyre::{Result, bail, ensure};
use engine::config::{ConfigAction, EngineConfig};
use std::path::Path;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
enum Profile { Low, Balanced, High }
impl Profile {
    fn parse(name: &str) -> Result<Self> {
        match name {
            "low" => Ok(Self::Low),
            "balanced" => Ok(Self::Balanced),
            "high" => Ok(Self::High),
            _ => bail!("expected low, balanced or high"),
        }
    }
    fn budgets(self) -> (&'static str, &'static str, &'static str, &'static str, &'static str, &'static str) {
        // radius, estimated streaming MiB, backlog, uploads MiB/frame, scene jobs, grass cache MiB
        match self {
            Self::Low => ("1", "768", "64", "4", "8", "16"),
            Self::Balanced => ("2", "1536", "128", "8", "16", "32"),
            Self::High => ("3", "3072", "256", "16", "32", "64"),
        }
    }
}
fn options(pack: &str, world: u32, x: i32, y: i32, profile: Profile) -> Vec<String> {
    let (radius, memory, backlog, upload, jobs, grass) = profile.budgets();
    let mut args = vec![
        "--assets".to_owned(), pack.to_owned(),
        "--worldspace".to_owned(), world.to_string(),
        "--grid-x".to_owned(), x.to_string(),
        "--grid-y".to_owned(), y.to_string(),
    ];
    args.extend([
        "--run-label", "OpenCreationEngine 0.5.0",
        "--adaptive-streaming", "--stream-radius", radius,
        "--streaming-memory-mib", memory, "--max-streaming-backlog", backlog,
        "--max-upload-mib-per-frame", upload, "--max-scene-loads", jobs,
        "--grass-cache-mib", grass,
    ].into_iter().map(str::to_owned));
    if profile == Profile::Low {
        args.extend(["--no-grass", "--no-tree-lod", "--no-object-lod"].into_iter().map(str::to_owned));
    }
    args
}
fn arguments(input: &[String]) -> Result<Vec<String>> {
    ensure!(input.len() == 5 || input.len() == 7,
        "usage: oce_renderer PACK WORLD_ID GRID_X GRID_Y PROFILE [--capture NEW_REPORT_DIR]");
    let pack = Path::new(&input[0]).canonicalize()?;
    ensure!(pack.is_dir() && pack.join("skyrim_world.db").is_file(), "not a converted world pack");
    let world: u32 = input[1].parse()?;
    let x: i32 = input[2].parse()?;
    let y: i32 = input[3].parse()?;
    ensure!(world != 0 && (-32768..=32767).contains(&x) && (-32768..=32767).contains(&y),
        "world ID and exterior grid are out of range");
    let profile = Profile::parse(&input[4])?;
    let mut args = options(pack.to_str().ok_or_else(|| color_eyre::eyre::eyre!("pack path is not UTF-8"))?, world,x,y,profile);
    if input.len() == 7 {
        ensure!(input[5] == "--capture", "unknown renderer option");
        let output = Path::new(&input[6]);
        // Never overwrite evidence from an earlier run.
        let parent = output.parent().filter(|p| !p.as_os_str().is_empty()).unwrap_or_else(|| Path::new(".")).canonicalize()?;
        let name = output.file_name().ok_or_else(|| color_eyre::eyre::eyre!("invalid report directory"))?;
        let output = parent.join(name);
        ensure!(!output.starts_with(&pack), "capture output must be outside the pack");
        std::fs::create_dir(&output)?;
        let report = output.join("benchmark.json");
        let screenshot = output.join("world.png");
        args.extend([
            "--benchmark-frames".to_owned(), "300".to_owned(),
            "--benchmark-warmup-frames".to_owned(), "120".to_owned(),
            "--benchmark-output".to_owned(), report.to_str().ok_or_else(|| color_eyre::eyre::eyre!("report path is not UTF-8"))?.to_owned(),
            "--acceptance-screenshot".to_owned(), screenshot.to_str().ok_or_else(|| color_eyre::eyre::eyre!("screenshot path is not UTF-8"))?.to_owned(),
        ]);
    }
    Ok(args)
}
fn main() -> Result<()> {
    color_eyre::install()?;
    let input: Vec<String> = std::env::args().skip(1).collect();
    if input.len() == 1 && input[0] == "--version" {
        println!("OpenCreationEngine renderer 0.5.0 (Mudcrab/Bevy backend)");
        return Ok(());
    }
    if input.len() == 1 && input[0] == "--help" {
        println!("oce_renderer PACK WORLD_ID GRID_X GRID_Y PROFILE [--capture NEW_REPORT_DIR]");
        return Ok(());
    }
    let args = arguments(&input)?;
    match EngineConfig::from_args(args)? {
        ConfigAction::Run(config) => match engine::run(*config) {
            Err(error) if error.downcast_ref::<engine::app::DeviceLost>().is_some() => {
                eprintln!("Renderer device lost: {error}");
                std::process::exit(i32::from(engine::app::EXIT_DEVICE_LOST));
            }
            result => result,
        },
        _ => bail!("unexpected renderer configuration"),
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn actual_upstream_parser_accepts_each_profile() {
        for (profile, radius) in [(Profile::Low,1), (Profile::Balanced,2), (Profile::High,3)] {
            let args = options("test pack",60,2,-3,profile);
            assert!(!args.iter().any(|a| a == "--allow-incomplete-assets" || a == "--benchmark-only"));
            let ConfigAction::Run(c) = EngineConfig::from_args(args).unwrap() else { panic!("expected runtime") };
            assert_eq!(c.stream_radius,radius);
            assert_eq!(c.start_grid,(2,-3));
        }
        assert!(Profile::parse("invalid").is_err());
    }
}
