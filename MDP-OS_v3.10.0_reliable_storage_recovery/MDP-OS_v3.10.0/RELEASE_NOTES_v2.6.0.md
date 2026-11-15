# MDP-OS v2.6.0 — PSA credentials and secure-update integration

## Implemented in source

- Persistent PSA AES-256-GCM key import/deletion retained and expanded with authenticated seal/open operations.
- PSA generates a fresh 12-byte nonce for each seal; output contains ciphertext followed by the 16-byte GCM tag. Optional AAD authenticates contextual metadata.
- Failed decrypt/authentication clears the provided plaintext buffer. Common PSA errors map to errno-style return values.
- Added `app/prj_security.conf` and `docs/security/PSA_CREDENTIALS_AND_SECURE_UPDATE.md`.
- Existing MCUboot wrapper supports test-upgrade request and image confirmation; signing helper is available under `scripts/security/`.

## Not implemented / not verified

- No full secure boot chain, hardware root of trust, key provisioning station, secure-element backend, protected monotonic anti-rollback counter, or OTA authorization server.
- MCUboot must verify image signatures; the application wrapper does not. Board-specific flash layout and MCUboot settings must be qualified.
- PSA persistent-key protection depends on the selected platform backend.
- No target builds, unit/integration tests, signing, OTA, power-loss, hardware security or clinical/regulatory validation were performed.
