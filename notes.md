Run this to grab objdump info from powershell

```bash
docker run --rm -v "${PWD}:/src" -w /src lp-efi-test-builder x86_64-linux-gnu-objdump -p build/BOOTX64.EFI
```

Previous results were

```angular2html
□ Others CodeBases\LattePandaMUMinimalTest○ docker run --rm -v "${PWD}:/src" -w /src lp-efi-test-builder x86_64-linux-gnu-objdump -p build/BOOTX64.EFI
build/BOOTX64.EFI:     file format pei-x86-64
Characteristics 0x226
        executable
        line numbers stripped
        large address aware
        debugging information removed
Time/Date               Thu Mar 12 20:08:39 2026
Magic                   020b    (PE32+)
MajorLinkerVersion      2
MinorLinkerVersion      42
SizeOfCode              0000000000000800
SizeOfInitializedData   0000000000000600
SizeOfUninitializedData 0000000000000000
AddressOfEntryPoint     0000000000000000
BaseOfCode              0000000000000000
ImageBase               0000000000000000
SectionAlignment        00001000
FileAlignment           00000200
MajorOSystemVersion     4
MinorOSystemVersion     0
MajorImageVersion       0
MinorImageVersion       0
MajorSubsystemVersion   5
MinorSubsystemVersion   2
Win32Version            00000000
SizeOfImage             00010d00
SizeOfHeaders           00000400
CheckSum                0000bb9b
Subsystem               0000000a        (EFI application)
DllCharacteristics      00000160
                                        HIGH_ENTROPY_VA
                                        DYNAMIC_BASE
                                        NX_COMPAT
SizeOfStackReserve      0000000000200000
SizeOfStackCommit       0000000000001000
SizeOfHeapReserve       0000000000100000
SizeOfHeapCommit        0000000000001000
LoaderFlags             00000000
NumberOfRvaAndSizes     00000010
The Data Directory
Entry 0 0000000000000000 00000000 Export Directory [.edata (or where ever we found it)]
Entry 1 0000000000000000 00000000 Import Directory [parts of .idata]
Entry 2 0000000000000000 00000000 Resource Directory [.rsrc]
Entry 3 0000000000000000 00000000 Exception Directory [.pdata]
Entry 4 0000000000000000 00000000 Security Directory
Entry 5 0000000000000000 00000000 Base Relocation Directory [.reloc]
Entry 6 0000000000000000 00000000 Debug Directory
Entry 7 0000000000000000 00000000 Description Directory
Entry 8 0000000000000000 00000000 Special Directory
Entry 9 0000000000000000 00000000 Thread Storage Directory [.tls]
Entry a 0000000000000000 00000000 Load Configuration Directory
Entry b 0000000000000000 00000000 Bound Import Directory
Entry c 0000000000000000 00000000 Import Address Table Directory
Entry d 0000000000000000 00000000 Delay Import Directory
Entry e 0000000000000000 00000000 CLR Runtime Header
Entry f 0000000000000000 00000000 Reserved
```

Check file format and disassembly of sections.

```bash
docker run --rm -v "${PWD}:/src" -w /src lp-efi-test-builder x86_64-linux-gnu-objdump -d build/BOOTX64.EFI | Select-Object -First 30
```

output results

```commandline
□ Others CodeBases\LattePandaMUMinimalTest○ docker run --rm -v "${PWD}:/src" -w /src lp-efi-test-builder x86_64-linux-gnu-objdump -d build/BOOTX64.EFI | Select-Object -First 30

build/BOOTX64.EFI:     file format pei-x86-64


Disassembly of section .text:

0000000000401000 <uart_puts>:
    401000:       44 0f b6 07             movzbl (%rdi),%r8d
    401004:       45 84 c0                test   %r8b,%r8b
    401007:       74 4b                   je     401054 <uart_puts+0x54>
    401009:       be fd 03 00 00          mov    $0x3fd,%esi
    40100e:       41 ba 0d 00 00 00       mov    $0xd,%r10d
    401014:       41 b9 f8 03 00 00       mov    $0x3f8,%r9d
    40101a:       66 0f 1f 44 00 00       nopw   0x0(%rax,%rax,1)
    401020:       41 80 f8 0a             cmp    $0xa,%r8b
    401024:       74 32                   je     401058 <uart_puts+0x58>
    401026:       48 83 c7 01             add    $0x1,%rdi
    40102a:       b9 00 00 10 00          mov    $0x100000,%ecx
    40102f:       eb 0c                   jmp    40103d <uart_puts+0x3d>
    401031:       0f 1f 80 00 00 00 00    nopl   0x0(%rax)
    401038:       83 e9 01                sub    $0x1,%ecx
    40103b:       74 07                   je     401044 <uart_puts+0x44>
    40103d:       89 f2                   mov    %esi,%edx
    40103f:       ec                      in     (%dx),%al
    401040:       a8 20                   test   $0x20,%al
    401042:       74 f4                   je     401038 <uart_puts+0x38>
    401044:       44 89 c0                mov    %r8d,%eax
    401047:       44 89 ca                mov    %r9d,%edx
    40104a:       ee                      out    %al,(%dx)
    40104b:       44 0f b6 07             movzbl (%rdi),%r8d
```

Here's how we look to see if the img file was formed correctly.

```angular2html
docker run --rm -v "${PWD}:/src" -w /src lp-efi-test-builder python3 -c "import os,subprocess; q=chr(34); p='build/lp-test.img'; env=dict(os.environ,MTOOLSRC='build/.mtoolsrc'); open('build/.mtoolsrc','w').write(f'mtools_skip_check=1\ndrive c: file={q}{p}{q} offset=1048576\n'); r=subprocess.run(['mdir','c:/EFI/BOOT/'],env=env,capture_output=True,text=True); print(r.stdout); print(r.stderr)"
```

