# Security policy

This repository publishes the PocketChat participant application.

## Reporting a vulnerability

Please do not post exploit details, live credentials, Wi-Fi passwords, invite codes, private keys, or sensitive packet captures in a public issue. Use GitHub's private vulnerability reporting for this repository if enabled; otherwise contact the repository maintainer privately before disclosure.

## Participant build scope

The participant build is compiled with `POCKETCHAT_ADMIN=0`. In that configuration the following are not compiled into the image at all: key-signing routines, the moderator key-decryption path, the moderator UI, and every routine that could hand a private-room key to a third party.

What remains is verification only — the device checks signatures on moderator notices against a public key — plus an inert stub in place of the key-envelope sender. A participant device therefore cannot disclose a private-room key to anyone, and no private key material exists in this repository.

## Security notes

- Private-room chat uses AES-GCM. Share invite codes only with intended participants.
- Wi-Fi file transfers use TCP on the local network and are not end-to-end encrypted. The receiver PIN is an acceptance check, not encryption.
- Keep the device, saved Wi-Fi credentials, and received files physically secure.
- Report suspected vulnerabilities with the affected version, reproduction steps, and impact; redact secrets and personal data.
