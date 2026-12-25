# CPU Support package for the iMXRT-Family from NXP

This repository contains a [CrossWorks](https://rowley.co.uk/arm/index.htm) CPU Support package for NXP i.MXRT microcontrollers. It provides CMSIS files, memory maps, register descriptions, and an external flash loader so CrossWorks can compile, debug, and program i.MX RT targets.

The Package is based on the [work from Rowley](https://www.rowleydownload.co.uk/arm/packages/iMXRT.htm). The original versions are included in the git-History and are tagged with a Rowley label.
This package enhances the original package by

- Using the latest CMSIS-Files and register-descriptions provided by NXP
- Enabling debugging in the external-SDRAM-memory
- Added a loader (in Source code) which supports different Flash memory targets
- Supporting both the FlexSPI and the newer xSPI memory interface
- Adding support for iMXRT600 / iMXRT700 / iMXRT1150 / iMXRT1180 (with restrictions)

Sample code for booting from external Flash can be found in this repository: https://github.com/Masmiseim36/Coremark_iMXRT

The following Controllers are supported:

- [iMXRT600](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt600-crossover-mcu-with-arm-cortex-m33-and-dsp-cores:i.MX-RT600)
- iMXRT700  
  Limited functionality:
  - the support is not yet complete
- [iMXRT1010](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1010-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1010)
- [iMXRT1015](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1015-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1015)
- [iMXRT1020](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1020-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1020)
- [iMXRT1024](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1024-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1024)
- [iMXRT1040](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1040-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1040)
- [iMXRT1050](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1050-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1050)
- [iMXRT1060](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1060-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1060)
- [iMXRT1064](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1064-crossover-mcu-with-arm-cortex-m7-core:i.MX-RT1064)
- iMXRT1150
- [iMXRT1160](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1160-crossover-high-performance-mcu-with-arm-cortex-m7-and-cortex-m4-cores:i.MX-RT1160)
- [iMXRT1170](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1170-crossover-mcu-family-first-ghz-mcu-with-arm-cortex-m7-and-cortex-m4-cores:i.MX-RT1170)
- [iMXRT1180](https://www.nxp.com/products/processors-and-microcontrollers/arm-microcontrollers/i-mx-rt-crossover-mcus/i-mx-rt1180-crossover-mcu-with-tsn-switch-and-edgelock:i.MX-RT1180)  
  Limited functionality:
  - Native dual-core debugging is not yet possible
  - the controller must be reset manually after each debugging process
  - Only the internal RAM memory is supported

Support for the iMXRT500 is prepared - CMSIS files, memory map, register descriptions and a loader configuration are present - but the family is not offered for selection yet, because the loader binary is still missing.

## Build and Install

The package is provided unpacked and has to be packed before it can be installed. Run `Build.sh` from a Bash shell to build the loader, clean the generated files and create the CPU support package automatically:

```bash
./Build.sh "C:/Program Files/Rowley CrossWorks for ARM 5.6"
```

The optional parameter must be the directory of the CrossWorks installation. The script checks that the directory contains `bin/crossbuild` or `bin/crossbuild.exe`. If no parameter is supplied, it uses `C:/Program Files/Rowley CrossWorks for ARM 5.6` by default. The generated package is written to `iMXRT.hzq` in the project root.

The package can also be built manually by opening `iMXRT.hzp` in the CrossWorks IDE and building the `iMXRT` project.

To install the newly created package, go to Tools -> Packages -> Manually Install Packages and choose the new file.
![Package Manager](./doc/Menu_PackageManagerManual.png)  
:grey_exclamation: Uninstall a possibly already existing iMXRT-CPU-Support package before installing the new one. The Folder Structure and the predefined macros are different, those packages are not compatible to each other. :grey_exclamation:

## The Loader

### How it works

The iMXRT is flashless, therefore you need to add external Flash to run the code from. You get Flash memory with different Interfaces (SPI, QSPI, OSPI, HyperInteface) and these interfaces speak often different dialects. To get access to those memories you need a software which configures the memory interface according the used Memory. This is done by the Loader.
The Loader is transmitted by the development Environment to the Internal-RAM of the controller and is executed there like a ‘normal’ application. After the Loader has initialized the interface, the Program Code is transmitted via the JTAG/SWD interface to the unused areas of the internal RAM and then written to the Flash memory by the Loader.
The Development-Environment instructs the Loader which interface should be used. This information is passed with the second parameter of the main function and is loaded via JTAG/SWD before executing the Loader
The following options are supported:

```C
enum class MemoryType
{
	Invalid     = 0,
	Hyperflash  = 1,
	OctaSPI_DDR = 2,
	OctaSPI     = 3,
	QuadSPI_DDR = 4,
	QuadSPI     = 5,
	SPI         = 6,
	Hyperram    = 7,
};
```

The lowest Nibble of the parameter is used to configure the first FlexSPI- or xSPI-Interface, the next nibble for the second interface if available on the target device.

`Hyperram` does not describe a flash memory. It only initializes the attached HyperRAM so that the memory can be used before and while debugging.

### Supported Flashes

The following flash memories were tested, and derivatives of these memories will presumably also work. Other memories can be supported by extending the loader.

- Adesto
  - AT25SF128A-SHB-T
  - ATXP032 (OctaSPI DDR)
- CYPRESS
  - S26KS512SDPBHI020
- Macronix
  - MX25L6433F
  - MX25UW6345G (OctaSPI DDR)
  - MX25UM51345G (OctaSPI DDR)
- ISSI
  - IS25LP064A
  - IS25WP064A
  - IS25WP128
  - IS25LX064/032 (OctaSPI DDR)
  - IS25WX064/032 (OctaSPI DDR)
- Micron (initial support)
  - MT35XU512ABA (OctaSPI DDR)
- Winbond
  - W25Q32JV-IQ/JQ
  - W25Q64JV
  - W25Q128JW
  - W25Q512NWEIQ
