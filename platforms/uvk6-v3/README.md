# UV-K6 V3 integration stage 1

Reference: https://github.com/armel/uv-k1-k5v3-firmware-custom/tree/83bb4dc1c441c14070b93833dd036eac1937313e
Apache-2.0 upstream; retain upstream notices when adapting drivers.

CI checks out the pinned reference and builds its Custom preset independently,
then cross-compiles the shared Triple Marine core as a static library.
No reference binary is published and no Triple Marine V3 flash image exists yet.
The legacy Makefile V3 guard remains active.

Next: connect startup, board GPIO, timer, LCD and keyboard, then RF and storage
with V3-specific calibration and flash layout. Verify bootloader format before
publishing any image. RADTEL is deferred.
