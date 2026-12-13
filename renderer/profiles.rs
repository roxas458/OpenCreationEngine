// SPDX-License-Identifier: GPL-3.0-or-later
use color_eyre::eyre::{Result, bail};
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Profile { Low, Balanced, High }
impl Profile {
    pub fn parse(name: &str) -> Result<Self> {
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
pub fn options(pack: &str, world: u32, x: i32, y: i32, profile: Profile) -> Vec<String> {
    let (radius, memory, backlog, upload, jobs, grass) = profile.budgets();
    let mut args = vec![
        "--assets".to_owned(), pack.to_owned(),
        "--worldspace".to_owned(), world.to_string(),
        "--grid-x".to_owned(), x.to_string(),
        "--grid-y".to_owned(), y.to_string(),
    ];
    args.extend([
        "--run-label", "OpenCreationEngine 0.9.0",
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
