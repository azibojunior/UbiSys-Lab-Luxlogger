#
# Generated Makefile - do not edit!
#
# Edit the Makefile in the project folder instead (../Makefile). Each target
# has a -pre and a -post target defined where you can add customized code.
#
# This makefile implements configuration specific macros and targets.


# Include project Makefile
ifeq "${IGNORE_LOCAL}" "TRUE"
# do not include local makefile. User is passing all local related variables already
else
include Makefile
# Include makefile containing local settings
ifeq "$(wildcard nbproject/Makefile-local-default.mk)" "nbproject/Makefile-local-default.mk"
include nbproject/Makefile-local-default.mk
endif
endif

# Environment
MKDIR=gnumkdir -p
RM=rm -f 
MV=mv 
CP=cp 

# Macros
CND_CONF=default
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
IMAGE_TYPE=debug
OUTPUT_SUFFIX=elf
DEBUGGABLE_SUFFIX=elf
FINAL_IMAGE=${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${OUTPUT_SUFFIX}
else
IMAGE_TYPE=production
OUTPUT_SUFFIX=hex
DEBUGGABLE_SUFFIX=elf
FINAL_IMAGE=${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${OUTPUT_SUFFIX}
endif

ifeq ($(COMPARE_BUILD), true)
COMPARISON_BUILD=-mafrlcsj
else
COMPARISON_BUILD=
endif

# Object Directory
OBJECTDIR=build/${CND_CONF}/${IMAGE_TYPE}

# Distribution Directory
DISTDIR=dist/${CND_CONF}/${IMAGE_TYPE}

# Source Files Quoted if spaced
SOURCEFILES_QUOTED_IF_SPACED=lib/mla_usb/src/usb_host.c lib/mla_usb/src/usb_host_msd.c lib/mla_usb/src/usb_host_msd_scsi.c lib/mla_fileio/src/fileio.c SH1101A.c main.c TouchSense.c RGBLeds.c Storage.c LuxCsv.c LuxFile.c Clock.c Sensor.c UI.c TextDisplay.c Font5x7.c config/usb_config.c DayData.c StackCheck.c UIDraw.c logger.c lux.c

# Object Files Quoted if spaced
OBJECTFILES_QUOTED_IF_SPACED=${OBJECTDIR}/lib/mla_usb/src/usb_host.o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o ${OBJECTDIR}/lib/mla_fileio/src/fileio.o ${OBJECTDIR}/SH1101A.o ${OBJECTDIR}/main.o ${OBJECTDIR}/TouchSense.o ${OBJECTDIR}/RGBLeds.o ${OBJECTDIR}/Storage.o ${OBJECTDIR}/LuxCsv.o ${OBJECTDIR}/LuxFile.o ${OBJECTDIR}/Clock.o ${OBJECTDIR}/Sensor.o ${OBJECTDIR}/UI.o ${OBJECTDIR}/TextDisplay.o ${OBJECTDIR}/Font5x7.o ${OBJECTDIR}/config/usb_config.o ${OBJECTDIR}/DayData.o ${OBJECTDIR}/StackCheck.o ${OBJECTDIR}/UIDraw.o ${OBJECTDIR}/logger.o ${OBJECTDIR}/lux.o
POSSIBLE_DEPFILES=${OBJECTDIR}/lib/mla_usb/src/usb_host.o.d ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o.d ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o.d ${OBJECTDIR}/lib/mla_fileio/src/fileio.o.d ${OBJECTDIR}/SH1101A.o.d ${OBJECTDIR}/main.o.d ${OBJECTDIR}/TouchSense.o.d ${OBJECTDIR}/RGBLeds.o.d ${OBJECTDIR}/Storage.o.d ${OBJECTDIR}/LuxCsv.o.d ${OBJECTDIR}/LuxFile.o.d ${OBJECTDIR}/Clock.o.d ${OBJECTDIR}/Sensor.o.d ${OBJECTDIR}/UI.o.d ${OBJECTDIR}/TextDisplay.o.d ${OBJECTDIR}/Font5x7.o.d ${OBJECTDIR}/config/usb_config.o.d ${OBJECTDIR}/DayData.o.d ${OBJECTDIR}/StackCheck.o.d ${OBJECTDIR}/UIDraw.o.d ${OBJECTDIR}/logger.o.d ${OBJECTDIR}/lux.o.d

# Object Files
OBJECTFILES=${OBJECTDIR}/lib/mla_usb/src/usb_host.o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o ${OBJECTDIR}/lib/mla_fileio/src/fileio.o ${OBJECTDIR}/SH1101A.o ${OBJECTDIR}/main.o ${OBJECTDIR}/TouchSense.o ${OBJECTDIR}/RGBLeds.o ${OBJECTDIR}/Storage.o ${OBJECTDIR}/LuxCsv.o ${OBJECTDIR}/LuxFile.o ${OBJECTDIR}/Clock.o ${OBJECTDIR}/Sensor.o ${OBJECTDIR}/UI.o ${OBJECTDIR}/TextDisplay.o ${OBJECTDIR}/Font5x7.o ${OBJECTDIR}/config/usb_config.o ${OBJECTDIR}/DayData.o ${OBJECTDIR}/StackCheck.o ${OBJECTDIR}/UIDraw.o ${OBJECTDIR}/logger.o ${OBJECTDIR}/lux.o

# Source Files
SOURCEFILES=lib/mla_usb/src/usb_host.c lib/mla_usb/src/usb_host_msd.c lib/mla_usb/src/usb_host_msd_scsi.c lib/mla_fileio/src/fileio.c SH1101A.c main.c TouchSense.c RGBLeds.c Storage.c LuxCsv.c LuxFile.c Clock.c Sensor.c UI.c TextDisplay.c Font5x7.c config/usb_config.c DayData.c StackCheck.c UIDraw.c logger.c lux.c



CFLAGS=
ASFLAGS=
LDLIBSOPTIONS=

############# Tool locations ##########################################
# If you copy a project from one host to another, the path where the  #
# compiler is installed may be different.                             #
# If you open this project with MPLAB X in the new host, this         #
# makefile will be regenerated and the paths will be corrected.       #
#######################################################################
# fixDeps replaces a bunch of sed/cat/printf statements that slow down the build
FIXDEPS=fixDeps

.build-conf:  ${BUILD_SUBPROJECTS}
ifneq ($(INFORMATION_MESSAGE), )
	@echo $(INFORMATION_MESSAGE)
endif
	${MAKE}  -f nbproject/Makefile-default.mk ${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${OUTPUT_SUFFIX}

MP_PROCESSOR_OPTION=24FJ256GB106
MP_LINKER_FILE_OPTION=,--script=p24FJ256GB106.gld
# ------------------------------------------------------------------------------------
# Rules for buildStep: compile
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
${OBJECTDIR}/lib/mla_usb/src/usb_host.o: lib/mla_usb/src/usb_host.c  .generated_files/flags/default/b2ae48f70c1d6c294ce6ebe866f62dda8937faf0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_usb/src" 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_usb/src/usb_host.c  -o ${OBJECTDIR}/lib/mla_usb/src/usb_host.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_usb/src/usb_host.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o: lib/mla_usb/src/usb_host_msd.c  .generated_files/flags/default/13fdb0565b4169c981096a37e385c9f6bc6ea34d .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_usb/src" 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_usb/src/usb_host_msd.c  -o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o: lib/mla_usb/src/usb_host_msd_scsi.c  .generated_files/flags/default/b5a9ff6396937c6450283f2281c72cb4f5478bd0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_usb/src" 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_usb/src/usb_host_msd_scsi.c  -o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lib/mla_fileio/src/fileio.o: lib/mla_fileio/src/fileio.c  .generated_files/flags/default/707cb260c0f3f40f6ff85c0190e42c12a19bc17c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_fileio/src" 
	@${RM} ${OBJECTDIR}/lib/mla_fileio/src/fileio.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_fileio/src/fileio.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_fileio/src/fileio.c  -o ${OBJECTDIR}/lib/mla_fileio/src/fileio.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_fileio/src/fileio.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/SH1101A.o: SH1101A.c  .generated_files/flags/default/3b1fddee444546061402c50cc5ee045895a2ab3 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/SH1101A.o.d 
	@${RM} ${OBJECTDIR}/SH1101A.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  SH1101A.c  -o ${OBJECTDIR}/SH1101A.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/SH1101A.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/main.o: main.c  .generated_files/flags/default/b5a71b7dbd8eca2c5bdb2466929eb829b39a3e7 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/main.o.d 
	@${RM} ${OBJECTDIR}/main.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  main.c  -o ${OBJECTDIR}/main.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/main.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/TouchSense.o: TouchSense.c  .generated_files/flags/default/98de4c0ff0eeed8672ac00fd6c688240ea135b1b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/TouchSense.o.d 
	@${RM} ${OBJECTDIR}/TouchSense.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  TouchSense.c  -o ${OBJECTDIR}/TouchSense.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/TouchSense.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/RGBLeds.o: RGBLeds.c  .generated_files/flags/default/ff776f168c06e352e9eb5c9098ad590095448700 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/RGBLeds.o.d 
	@${RM} ${OBJECTDIR}/RGBLeds.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  RGBLeds.c  -o ${OBJECTDIR}/RGBLeds.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/RGBLeds.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Storage.o: Storage.c  .generated_files/flags/default/5b1dec017056b0b6c5997ed966fd5ec1c108205a .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Storage.o.d 
	@${RM} ${OBJECTDIR}/Storage.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Storage.c  -o ${OBJECTDIR}/Storage.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Storage.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/LuxCsv.o: LuxCsv.c  .generated_files/flags/default/562a908b9f093c29aa42ef281dbca66b1f3c1bbe .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/LuxCsv.o.d 
	@${RM} ${OBJECTDIR}/LuxCsv.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  LuxCsv.c  -o ${OBJECTDIR}/LuxCsv.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/LuxCsv.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/LuxFile.o: LuxFile.c  .generated_files/flags/default/32b9b5dde4cedded5147f5d8bb9eb39709ea59e2 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/LuxFile.o.d 
	@${RM} ${OBJECTDIR}/LuxFile.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  LuxFile.c  -o ${OBJECTDIR}/LuxFile.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/LuxFile.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Clock.o: Clock.c  .generated_files/flags/default/5498de901f25b4c4c7ec7cea843e929356fe4bc0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Clock.o.d 
	@${RM} ${OBJECTDIR}/Clock.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Clock.c  -o ${OBJECTDIR}/Clock.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Clock.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Sensor.o: Sensor.c  .generated_files/flags/default/a8b284c1c31b54a5214db0bc26753cafbd2ea828 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Sensor.o.d 
	@${RM} ${OBJECTDIR}/Sensor.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Sensor.c  -o ${OBJECTDIR}/Sensor.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Sensor.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/UI.o: UI.c  .generated_files/flags/default/21536b8ccb3fae53354ba570c769c0b13be8155 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/UI.o.d 
	@${RM} ${OBJECTDIR}/UI.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  UI.c  -o ${OBJECTDIR}/UI.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/UI.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/TextDisplay.o: TextDisplay.c  .generated_files/flags/default/eca2cf16ab68eab1139e6cca30081807b5028462 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/TextDisplay.o.d 
	@${RM} ${OBJECTDIR}/TextDisplay.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  TextDisplay.c  -o ${OBJECTDIR}/TextDisplay.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/TextDisplay.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Font5x7.o: Font5x7.c  .generated_files/flags/default/86ccbf1397d93cccda3a994face365f31528a042 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Font5x7.o.d 
	@${RM} ${OBJECTDIR}/Font5x7.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Font5x7.c  -o ${OBJECTDIR}/Font5x7.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Font5x7.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/config/usb_config.o: config/usb_config.c  .generated_files/flags/default/cfa55ef6b640d21b348e34a8ef488fdb6402d3c0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/config" 
	@${RM} ${OBJECTDIR}/config/usb_config.o.d 
	@${RM} ${OBJECTDIR}/config/usb_config.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  config/usb_config.c  -o ${OBJECTDIR}/config/usb_config.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/config/usb_config.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/DayData.o: DayData.c  .generated_files/flags/default/6701f9dac1f5066b9b85573e7ca0baa51d454bd8 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/DayData.o.d 
	@${RM} ${OBJECTDIR}/DayData.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  DayData.c  -o ${OBJECTDIR}/DayData.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/DayData.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/StackCheck.o: StackCheck.c  .generated_files/flags/default/7db494daca571712bfbdcc1f4b08e7059500afee .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/StackCheck.o.d 
	@${RM} ${OBJECTDIR}/StackCheck.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  StackCheck.c  -o ${OBJECTDIR}/StackCheck.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/StackCheck.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/UIDraw.o: UIDraw.c  .generated_files/flags/default/b68f43e94897b546e99a455ae4773899efb6ebd2 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/UIDraw.o.d 
	@${RM} ${OBJECTDIR}/UIDraw.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  UIDraw.c  -o ${OBJECTDIR}/UIDraw.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/UIDraw.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/logger.o: logger.c  .generated_files/flags/default/18e3ae420f83cadc88000bee8bbd29e789128f .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/logger.o.d 
	@${RM} ${OBJECTDIR}/logger.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  logger.c  -o ${OBJECTDIR}/logger.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/logger.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lux.o: lux.c  .generated_files/flags/default/6380e7ab36ea275d70dd4f5626b9071c46740ee0 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/lux.o.d 
	@${RM} ${OBJECTDIR}/lux.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lux.c  -o ${OBJECTDIR}/lux.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lux.o.d"      -g -D__DEBUG     -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
else
${OBJECTDIR}/lib/mla_usb/src/usb_host.o: lib/mla_usb/src/usb_host.c  .generated_files/flags/default/d7f74898a047c0b829ba4f892982d438bc75929e .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_usb/src" 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_usb/src/usb_host.c  -o ${OBJECTDIR}/lib/mla_usb/src/usb_host.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_usb/src/usb_host.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o: lib/mla_usb/src/usb_host_msd.c  .generated_files/flags/default/ee3146dbdef6d43ff1da54b15284a48b9087490c .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_usb/src" 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_usb/src/usb_host_msd.c  -o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_usb/src/usb_host_msd.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o: lib/mla_usb/src/usb_host_msd_scsi.c  .generated_files/flags/default/2886e2ca991cb7c545c55c7824415f2f5b9568c7 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_usb/src" 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_usb/src/usb_host_msd_scsi.c  -o ${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_usb/src/usb_host_msd_scsi.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lib/mla_fileio/src/fileio.o: lib/mla_fileio/src/fileio.c  .generated_files/flags/default/b1fbb539d1d2e9af5f3fd3a193a589afdd52d00 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/lib/mla_fileio/src" 
	@${RM} ${OBJECTDIR}/lib/mla_fileio/src/fileio.o.d 
	@${RM} ${OBJECTDIR}/lib/mla_fileio/src/fileio.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lib/mla_fileio/src/fileio.c  -o ${OBJECTDIR}/lib/mla_fileio/src/fileio.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lib/mla_fileio/src/fileio.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/SH1101A.o: SH1101A.c  .generated_files/flags/default/8b2e453ec2898b664b0c8505c658eb5def62e035 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/SH1101A.o.d 
	@${RM} ${OBJECTDIR}/SH1101A.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  SH1101A.c  -o ${OBJECTDIR}/SH1101A.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/SH1101A.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/main.o: main.c  .generated_files/flags/default/922579f92ef6f6499c9b3d29f314d887e8c473c9 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/main.o.d 
	@${RM} ${OBJECTDIR}/main.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  main.c  -o ${OBJECTDIR}/main.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/main.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/TouchSense.o: TouchSense.c  .generated_files/flags/default/607a273f91f18c524ccac038dca9c52f2297ddc1 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/TouchSense.o.d 
	@${RM} ${OBJECTDIR}/TouchSense.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  TouchSense.c  -o ${OBJECTDIR}/TouchSense.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/TouchSense.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/RGBLeds.o: RGBLeds.c  .generated_files/flags/default/3266d525e2eb688a5cb24ef71d80a4b43cd5fe73 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/RGBLeds.o.d 
	@${RM} ${OBJECTDIR}/RGBLeds.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  RGBLeds.c  -o ${OBJECTDIR}/RGBLeds.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/RGBLeds.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Storage.o: Storage.c  .generated_files/flags/default/ad519f1fccf57c37de7ecf6fabf65a046d3dc98f .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Storage.o.d 
	@${RM} ${OBJECTDIR}/Storage.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Storage.c  -o ${OBJECTDIR}/Storage.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Storage.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/LuxCsv.o: LuxCsv.c  .generated_files/flags/default/488a053f65852b896e4c800d47948435b7f29e57 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/LuxCsv.o.d 
	@${RM} ${OBJECTDIR}/LuxCsv.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  LuxCsv.c  -o ${OBJECTDIR}/LuxCsv.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/LuxCsv.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/LuxFile.o: LuxFile.c  .generated_files/flags/default/aae3f845562c542064d424daa8bf88b3a62ae061 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/LuxFile.o.d 
	@${RM} ${OBJECTDIR}/LuxFile.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  LuxFile.c  -o ${OBJECTDIR}/LuxFile.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/LuxFile.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Clock.o: Clock.c  .generated_files/flags/default/7c0910d1b72daea78764663402df3c4c430df6f8 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Clock.o.d 
	@${RM} ${OBJECTDIR}/Clock.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Clock.c  -o ${OBJECTDIR}/Clock.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Clock.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Sensor.o: Sensor.c  .generated_files/flags/default/bfe0738bdae2b129e2e641d59057060a40402460 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Sensor.o.d 
	@${RM} ${OBJECTDIR}/Sensor.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Sensor.c  -o ${OBJECTDIR}/Sensor.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Sensor.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/UI.o: UI.c  .generated_files/flags/default/f039b648767ec2602e4247db8792bb09325d233f .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/UI.o.d 
	@${RM} ${OBJECTDIR}/UI.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  UI.c  -o ${OBJECTDIR}/UI.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/UI.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/TextDisplay.o: TextDisplay.c  .generated_files/flags/default/328c71f7aefe39481d30a5f1022737e026d3756f .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/TextDisplay.o.d 
	@${RM} ${OBJECTDIR}/TextDisplay.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  TextDisplay.c  -o ${OBJECTDIR}/TextDisplay.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/TextDisplay.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/Font5x7.o: Font5x7.c  .generated_files/flags/default/bb2c69411e903ebb2105dcd94d1a12d13bbea246 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/Font5x7.o.d 
	@${RM} ${OBJECTDIR}/Font5x7.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  Font5x7.c  -o ${OBJECTDIR}/Font5x7.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/Font5x7.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/config/usb_config.o: config/usb_config.c  .generated_files/flags/default/2092bb171cf89b1e0ad04686059e8de002a3f6eb .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}/config" 
	@${RM} ${OBJECTDIR}/config/usb_config.o.d 
	@${RM} ${OBJECTDIR}/config/usb_config.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  config/usb_config.c  -o ${OBJECTDIR}/config/usb_config.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/config/usb_config.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/DayData.o: DayData.c  .generated_files/flags/default/49a91d4761aa3eb8b70b429f7a1493afceb13c9b .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/DayData.o.d 
	@${RM} ${OBJECTDIR}/DayData.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  DayData.c  -o ${OBJECTDIR}/DayData.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/DayData.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/StackCheck.o: StackCheck.c  .generated_files/flags/default/3843469abbcfb217236d7e16a574f0fffdf1fbca .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/StackCheck.o.d 
	@${RM} ${OBJECTDIR}/StackCheck.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  StackCheck.c  -o ${OBJECTDIR}/StackCheck.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/StackCheck.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/UIDraw.o: UIDraw.c  .generated_files/flags/default/b3602a1b874080e69625bf7800b244543ba96182 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/UIDraw.o.d 
	@${RM} ${OBJECTDIR}/UIDraw.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  UIDraw.c  -o ${OBJECTDIR}/UIDraw.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/UIDraw.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/logger.o: logger.c  .generated_files/flags/default/9f9742617a1fbdadfbde05a7eb357a7cdc465f22 .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/logger.o.d 
	@${RM} ${OBJECTDIR}/logger.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  logger.c  -o ${OBJECTDIR}/logger.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/logger.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
${OBJECTDIR}/lux.o: lux.c  .generated_files/flags/default/c34a798d9d770293d75e44c34ce433e590d384aa .generated_files/flags/default/da39a3ee5e6b4b0d3255bfef95601890afd80709
	@${MKDIR} "${OBJECTDIR}" 
	@${RM} ${OBJECTDIR}/lux.o.d 
	@${RM} ${OBJECTDIR}/lux.o 
	${MP_CC} $(MP_EXTRA_CC_PRE)  lux.c  -o ${OBJECTDIR}/lux.o  -c -mcpu=$(MP_PROCESSOR_OPTION)  -MP -MMD -MF "${OBJECTDIR}/lux.o.d"        -g -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -O0 -I"config" -I"lib/mla_usb/inc" -I"lib/mla_fileio/inc" -msmart-io=1 -Wall -msfr-warn=off    -mdfp="${DFP_DIR}/xc16"
	
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: assemble
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
else
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: assemblePreproc
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
else
endif

# ------------------------------------------------------------------------------------
# Rules for buildStep: link
ifeq ($(TYPE_IMAGE), DEBUG_RUN)
${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${OUTPUT_SUFFIX}: ${OBJECTFILES}  nbproject/Makefile-${CND_CONF}.mk    
	@${MKDIR} ${DISTDIR} 
	${MP_CC} $(MP_EXTRA_LD_PRE)  -o ${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${OUTPUT_SUFFIX}  ${OBJECTFILES_QUOTED_IF_SPACED}      -mcpu=$(MP_PROCESSOR_OPTION)        -D__DEBUG=__DEBUG   -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)   -mreserve=data@0x800:0x84F   -Wl,,,--defsym=__MPLAB_BUILD=1,--defsym=__MPLAB_DEBUG=1,--defsym=__DEBUG=1,-D__DEBUG=__DEBUG,,$(MP_LINKER_FILE_OPTION),--heap=2048,--stack=16,--check-sections,--data-init,--pack-data,--handles,--no-gc-sections,--fill-upper=0,--stackguard=16,--no-force-link,--smart-io,-Map="${DISTDIR}/${PROJECTNAME}.${IMAGE_TYPE}.map",--report-mem,--memorysummary,${DISTDIR}/memoryfile.xml$(MP_EXTRA_LD_POST)  -mdfp="${DFP_DIR}/xc16" 
	
else
${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${OUTPUT_SUFFIX}: ${OBJECTFILES}  nbproject/Makefile-${CND_CONF}.mk   
	@${MKDIR} ${DISTDIR} 
	${MP_CC} $(MP_EXTRA_LD_PRE)  -o ${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${DEBUGGABLE_SUFFIX}  ${OBJECTFILES_QUOTED_IF_SPACED}      -mcpu=$(MP_PROCESSOR_OPTION)        -omf=elf -DXPRJ_default=$(CND_CONF)    $(COMPARISON_BUILD)  -Wl,,,--defsym=__MPLAB_BUILD=1,$(MP_LINKER_FILE_OPTION),--heap=2048,--stack=16,--check-sections,--data-init,--pack-data,--handles,--no-gc-sections,--fill-upper=0,--stackguard=16,--no-force-link,--smart-io,-Map="${DISTDIR}/${PROJECTNAME}.${IMAGE_TYPE}.map",--report-mem,--memorysummary,${DISTDIR}/memoryfile.xml$(MP_EXTRA_LD_POST)  -mdfp="${DFP_DIR}/xc16" 
	${MP_CC_DIR}\\xc-dsc-bin2hex ${DISTDIR}/UbiSys-Lab-Luxlogger-intergration.${IMAGE_TYPE}.${DEBUGGABLE_SUFFIX} -a  -omf=elf   -mdfp="${DFP_DIR}/xc16" 
	
endif


# Subprojects
.build-subprojects:


# Subprojects
.clean-subprojects:

# Clean Targets
.clean-conf: ${CLEAN_SUBPROJECTS}
	${RM} -r ${OBJECTDIR}
	${RM} -r ${DISTDIR}

# Enable dependency checking
.dep.inc: .depcheck-impl

DEPFILES=$(wildcard ${POSSIBLE_DEPFILES})
ifneq (${DEPFILES},)
include ${DEPFILES}
endif
