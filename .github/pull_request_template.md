## What changed

<!-- One or two sentences. Link the issue this addresses. -->

## Area

- [ ] Chat rooms
- [ ] Private rooms and encryption
- [ ] Languages and input layouts
- [ ] Wi-Fi / ESP-NOW connectivity
- [ ] File transfer
- [ ] Display, power, and usability
- [ ] Documentation and build

## Testing

- [ ] `pio run -e cardputer-adv` succeeds
- [ ] Tested on physical Cardputer-Adv hardware — describe what you exercised below
- [ ] The built image is app-only (`esptool.py image_info` reports ESP32-S3 with a valid checksum)

Hardware and steps tested:

<!-- Device, connection mode, languages/layouts, what you tried, what you saw. -->

## Checklist

- [ ] The change is limited to the participant application
- [ ] No credentials, keys, personal data, or build caches are included
- [ ] English and Polish documentation updated if behaviour, controls, or defaults changed
- [ ] `release/` artifacts are untouched unless this PR is a release refresh
