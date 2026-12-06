# Security

This project is an early preview and has no security support SLA. Use the latest published preview when reporting an issue.

For a vulnerability, use GitHub's private vulnerability reporting option if enabled. If it is unavailable, open an issue asking for a private reporting channel without publishing exploit details, credentials or sensitive recordings. A private reporting channel is not promised until configured.

Review source and package checksums before installation. The plugins process video in memory. The companion apps use loopback UDP; ShowRecorder intentionally writes OSC recordings to paths selected by the user. Recordings may contain control names and text values. Do not publish real show recordings without reviewing them.
