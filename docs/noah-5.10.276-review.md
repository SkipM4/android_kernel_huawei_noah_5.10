# Linux 5.10.276 stable integration review

Base `ca02d3d69` (5.10.275/v171). Reviewed the kernel.org stable delta and
replayed changes in order in an isolated tree. This is a selected integration,
not a full stable merge.

The release contains 260 non-version changes: 254 applied directly, three
were adapted, and three were not replayed. Two regulator changes target
`drivers/regulator/qcom_spmi-regulator.c`, which is absent from this product
tree. The page allocator patch did not apply to the local implementation and
was left out pending a product-specific review.

The candidate passed isolated and formal `builtin` builds. The compatibility
pass sampled 126 structures: 125 matched the prior layout; `regmap_config`
used existing padding without moving older fields. There was one new export
and 93 changed common symbol CRCs. The saved stock modules retain pre-existing
import/CRC incompatibilities; this check does not establish KMI parity.

The public source snapshot was archived at
`releases/Noah-Linux-5.10.276-v173-source.tar.gz` and built from the extracted
archive with the device `builtin` profile. The build completed with vmlinux,
modules and Image.gz; embedded config, AVB and both module CMS checks passed.
The resulting v173 boot image was flashed to `boot`. First boot and a normal
reboot reached 5.10.276 with SELinux Enforcing, and full boot readback matched
the image byte for byte. Probes covered storage/F2FS, UFS, USB gadget, device
mapper, schedutil, networking, rename, xattrs, inotify, memfd seals and service
availability. The separate ramdisk, vbmeta and user data were not changed.

Archive SHA-256:
`77d8772da77d2ddbf3ff44c3e9d057251c48828dd20cf8a6acb353303b416afd`

v173 boot image SHA-256:
`c735bfaf1e95bba2e9547120e2c0b2901ad24db3dd538ca0906ff4399b3be20f`
