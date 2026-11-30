# Release archives

After any code change, rebuild both release archives before completing the task. Use `make -f makefile_archive SYS=AOS4` for `rVNCd.lha` and `make -f makefile_archive SYS=AOS3` for `rVNCd_aos3.lha`. Set `AMISSL_CFLAGS` to the AmiSSL SDK include directory when the AmigaOS 4 compiler needs it. The archive targets test each package before replacing the previous version.

In every server archive, name the executable `rVNCd` and its Workbench
icon `rVNCd.info`, regardless of build options.

Strip every built executable. Use the AmigaOS 4 strip tool for ELF and
pass `-s` to the AmigaOS 3 Hunk linker.
