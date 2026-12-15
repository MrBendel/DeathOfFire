#---------------------------------------------------------------------------------------------------------------------
# Death of Fire - Butano project makefile (see butano/template/Makefile for every option)
#---------------------------------------------------------------------------------------------------------------------
TARGET      	:=  DeathOfFire
BUILD       	:=  build
LIBBUTANO   	:=  butano/butano
PYTHON      	:=  python
SOURCES     	:=  src butano/common/src
INCLUDES    	:=  include butano/common/include
DATA        	:=
GRAPHICS    	:=  gen/graphics butano/common/graphics
AUDIO       	:=  gen/audio
AUDIOBACKEND	:=  maxmod
AUDIOTOOL		:=
DMGAUDIO    	:=
DMGAUDIOBACKEND	:=  default
ROMTITLE    	:=  DEATH OF FIRE
ROMCODE     	:=  ADFE
USERFLAGS   	:=  -DBN_CFG_SPRITES_MAX_SORT_LAYERS=128
USERCXXFLAGS	:=
USERASFLAGS 	:=
USERLDFLAGS 	:=
USERLIBDIRS 	:=
USERLIBS    	:=
DEFAULTLIBS 	:=
STACKTRACE		:=
USERBUILD   	:=
EXTTOOL     	:=

# Merge committed stand-ins with private art overrides (art/) into gen/ before Butano imports them.
ifneq ($(BUILD),$(notdir $(CURDIR)))
    $(info $(shell $(PYTHON) scripts/merge_art.py))
endif

ifndef LIBBUTANOABS
	export LIBBUTANOABS	:=	$(realpath $(LIBBUTANO))
endif

include $(LIBBUTANOABS)/butano.mak
