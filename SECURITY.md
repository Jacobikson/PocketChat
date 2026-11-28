# Security policy

This repository publishes the PocketChat participant application.

## Reporting a vulnerability

Please do not post exploit details, live credentials, Wi-Fi passwords, invite codes, private keys, or sensitive packet captures in a public issue. Use GitHub's private vulnerability reporting for this repository if enabled; otherwise contact the repository maintainer privately before disclosure.

## Security notes

- Private-room chat uses AES-GCM. Share invite codes only with intended participants.
- Wi-Fi file transfers use TCP on the local network and are not end-to-end encrypted. The receiver PIN is an acceptance check, not encryption.
- Keep the device, saved Wi-Fi credentials, and received files physically secure.
- Report suspected vulnerabilities with the affected version, reproduction steps, and impact; redact secrets and personal data.
