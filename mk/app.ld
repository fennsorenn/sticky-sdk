/*
 * app.ld - layout tweak for seed apps, added on top of the default -shared script.
 *
 * elf_loader 2.1.0 rounds the loaded .text size up to 4 bytes but resolves
 * addresses by section range. If .rodata starts unaligned right after .text,
 * its first bytes fall inside the rounded .text range and get remapped to the
 * instruction bus, where byte reads fault (LoadStoreError on ESP32-S3).
 * Aligning .rodata keeps the ranges disjoint.
 */
SECTIONS
{
  .rodata : ALIGN(4) { *(.rodata .rodata.* .gnu.linkonce.r.*) }
}
INSERT AFTER .text;
