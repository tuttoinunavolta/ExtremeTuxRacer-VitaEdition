cmake_minimum_required(VERSION 3.16)

if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
  if(DEFINED ENV{VITASDK})
    set(CMAKE_TOOLCHAIN_FILE "$ENV{VITASDK}/share/vita.toolchain.cmake" CACHE PATH "")
  else()
    message(FATAL_ERROR "Imposta la variabile VITASDK")
  endif()
endif()

project(ExtremeTuxRacer CXX C)
include("${VITASDK}/share/vita.cmake" REQUIRED)

set(VITA_APP_NAME "Extreme Tux Racer")
set(VITA_TITLEID "ETRV00001")
set(VITA_VERSION "01.00")

find_package(PkgConfig REQUIRED)
pkg_check_modules(DEPS REQUIRED sdl2 SDL2_image SDL2_mixer freetype2)

# La versione dei dati e' un riassunto del contenuto: cambia solo se cambiano.
file(GLOB_RECURSE DATA_FILES RELATIVE ${CMAKE_SOURCE_DIR} CONFIGURE_DEPENDS data/*)
list(SORT DATA_FILES)
set(DATA_SUMS "")
foreach(f ${DATA_FILES})
  file(MD5 ${CMAKE_SOURCE_DIR}/${f} sum)
  string(APPEND DATA_SUMS "${f} ${sum}\n")
endforeach()
string(MD5 DATA_HASH "${DATA_SUMS}")
string(SUBSTRING ${DATA_HASH} 0 6 DATA_VERSION)
file(WRITE ${CMAKE_BINARY_DIR}/version.txt "${DATA_VERSION}")

file(GLOB SOURCES src/*.cpp vita/*.cpp)
add_executable(etr ${SOURCES})
target_compile_options(etr PRIVATE -O3 -ffast-math -Wno-write-strings ${DEPS_STATIC_CFLAGS})
target_include_directories(etr PRIVATE src vita)
target_compile_definitions(etr PRIVATE DATA_VERSION="${DATA_VERSION}")

target_link_libraries(etr
  vitaGL vitashark SceShaccCgExt mathneon taihen_stub
  ${DEPS_STATIC_LDFLAGS}
  SceShaccCg_stub SceKernelDmacMgr_stub SceGxm_stub SceDisplay_stub
  SceCommonDialog_stub SceAppMgr_stub SceSysmodule_stub SceCtrl_stub
  SceTouch_stub SceMotion_stub ScePower_stub SceAudio_stub SceAudioIn_stub
  SceHid_stub m
)

# spazio tra codice e dati per le tabelle che aggiunge vita-elf-create: senza,
# la build fallisce ("Cannot allocate ... for SCE data") a seconda della dimensione
target_link_options(etr PRIVATE -Wl,--defsym=__sce_headroom=0x10000)

vita_create_self(eboot.bin etr)
vita_create_vpk(ExtremeTuxRacer.vpk ${VITA_TITLEID} eboot.bin
  VERSION ${VITA_VERSION}
  NAME ${VITA_APP_NAME}
  FILE sce_sys/icon0.png sce_sys/icon0.png
  FILE sce_sys/livearea/contents/bg.png sce_sys/livearea/contents/bg.png
  FILE sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/startup.png
  FILE sce_sys/livearea/contents/template.xml sce_sys/livearea/contents/template.xml
  FILE sce_sys/manual/001.png sce_sys/manual/001.png
  FILE sce_sys/manual/002.png sce_sys/manual/002.png
  FILE sce_sys/manual/003.png sce_sys/manual/003.png
  FILE sce_sys/manual/004.png sce_sys/manual/004.png
  FILE sce_sys/manual/005.png sce_sys/manual/005.png
  FILE sce_sys/manual/006.png sce_sys/manual/006.png
  FILE sce_sys/manual/02/001.png sce_sys/manual/02/001.png
  FILE sce_sys/manual/02/002.png sce_sys/manual/02/002.png
  FILE sce_sys/manual/02/003.png sce_sys/manual/02/003.png
  FILE sce_sys/manual/02/004.png sce_sys/manual/02/004.png
  FILE sce_sys/manual/02/005.png sce_sys/manual/02/005.png
  FILE sce_sys/manual/02/006.png sce_sys/manual/02/006.png
  FILE sce_sys/manual/03/001.png sce_sys/manual/03/001.png
  FILE sce_sys/manual/03/002.png sce_sys/manual/03/002.png
  FILE sce_sys/manual/03/003.png sce_sys/manual/03/003.png
  FILE sce_sys/manual/03/004.png sce_sys/manual/03/004.png
  FILE sce_sys/manual/03/005.png sce_sys/manual/03/005.png
  FILE sce_sys/manual/03/006.png sce_sys/manual/03/006.png
  FILE sce_sys/manual/04/001.png sce_sys/manual/04/001.png
  FILE sce_sys/manual/04/002.png sce_sys/manual/04/002.png
  FILE sce_sys/manual/04/003.png sce_sys/manual/04/003.png
  FILE sce_sys/manual/04/004.png sce_sys/manual/04/004.png
  FILE sce_sys/manual/04/005.png sce_sys/manual/04/005.png
  FILE sce_sys/manual/04/006.png sce_sys/manual/04/006.png
  FILE sce_sys/manual/05/001.png sce_sys/manual/05/001.png
  FILE sce_sys/manual/05/002.png sce_sys/manual/05/002.png
  FILE sce_sys/manual/05/003.png sce_sys/manual/05/003.png
  FILE sce_sys/manual/05/004.png sce_sys/manual/05/004.png
  FILE sce_sys/manual/05/005.png sce_sys/manual/05/005.png
  FILE sce_sys/manual/05/006.png sce_sys/manual/05/006.png
  FILE sce_sys/manual/07/001.png sce_sys/manual/07/001.png
  FILE sce_sys/manual/07/002.png sce_sys/manual/07/002.png
  FILE sce_sys/manual/07/003.png sce_sys/manual/07/003.png
  FILE sce_sys/manual/07/004.png sce_sys/manual/07/004.png
  FILE sce_sys/manual/07/005.png sce_sys/manual/07/005.png
  FILE sce_sys/manual/07/006.png sce_sys/manual/07/006.png
  FILE sce_sys/manual/08/001.png sce_sys/manual/08/001.png
  FILE sce_sys/manual/08/002.png sce_sys/manual/08/002.png
  FILE sce_sys/manual/08/003.png sce_sys/manual/08/003.png
  FILE sce_sys/manual/08/004.png sce_sys/manual/08/004.png
  FILE sce_sys/manual/08/005.png sce_sys/manual/08/005.png
  FILE sce_sys/manual/08/006.png sce_sys/manual/08/006.png
  FILE sce_sys/manual/17/001.png sce_sys/manual/17/001.png
  FILE sce_sys/manual/17/002.png sce_sys/manual/17/002.png
  FILE sce_sys/manual/17/003.png sce_sys/manual/17/003.png
  FILE sce_sys/manual/17/004.png sce_sys/manual/17/004.png
  FILE sce_sys/manual/17/005.png sce_sys/manual/17/005.png
  FILE sce_sys/manual/17/006.png sce_sys/manual/17/006.png
  FILE sce_sys/manual/06/001.png sce_sys/manual/06/001.png
  FILE sce_sys/manual/06/002.png sce_sys/manual/06/002.png
  FILE sce_sys/manual/06/003.png sce_sys/manual/06/003.png
  FILE sce_sys/manual/06/004.png sce_sys/manual/06/004.png
  FILE sce_sys/manual/06/005.png sce_sys/manual/06/005.png
  FILE sce_sys/manual/06/006.png sce_sys/manual/06/006.png
  FILE sce_sys/manual/12/001.png sce_sys/manual/12/001.png
  FILE sce_sys/manual/12/002.png sce_sys/manual/12/002.png
  FILE sce_sys/manual/12/003.png sce_sys/manual/12/003.png
  FILE sce_sys/manual/12/004.png sce_sys/manual/12/004.png
  FILE sce_sys/manual/12/005.png sce_sys/manual/12/005.png
  FILE sce_sys/manual/12/006.png sce_sys/manual/12/006.png
  FILE sce_sys/manual/13/001.png sce_sys/manual/13/001.png
  FILE sce_sys/manual/13/002.png sce_sys/manual/13/002.png
  FILE sce_sys/manual/13/003.png sce_sys/manual/13/003.png
  FILE sce_sys/manual/13/004.png sce_sys/manual/13/004.png
  FILE sce_sys/manual/13/005.png sce_sys/manual/13/005.png
  FILE sce_sys/manual/13/006.png sce_sys/manual/13/006.png
  FILE sce_sys/manual/14/001.png sce_sys/manual/14/001.png
  FILE sce_sys/manual/14/002.png sce_sys/manual/14/002.png
  FILE sce_sys/manual/14/003.png sce_sys/manual/14/003.png
  FILE sce_sys/manual/14/004.png sce_sys/manual/14/004.png
  FILE sce_sys/manual/14/005.png sce_sys/manual/14/005.png
  FILE sce_sys/manual/14/006.png sce_sys/manual/14/006.png
  FILE sce_sys/manual/16/001.png sce_sys/manual/16/001.png
  FILE sce_sys/manual/16/002.png sce_sys/manual/16/002.png
  FILE sce_sys/manual/16/003.png sce_sys/manual/16/003.png
  FILE sce_sys/manual/16/004.png sce_sys/manual/16/004.png
  FILE sce_sys/manual/16/005.png sce_sys/manual/16/005.png
  FILE sce_sys/manual/16/006.png sce_sys/manual/16/006.png
  FILE sce_sys/manual/19/001.png sce_sys/manual/19/001.png
  FILE sce_sys/manual/19/002.png sce_sys/manual/19/002.png
  FILE sce_sys/manual/19/003.png sce_sys/manual/19/003.png
  FILE sce_sys/manual/19/004.png sce_sys/manual/19/004.png
  FILE sce_sys/manual/19/005.png sce_sys/manual/19/005.png
  FILE sce_sys/manual/19/006.png sce_sys/manual/19/006.png
  # data/ non sta nel VPK: si installa in ux0:data/ExtremeTuxRacer/data
)
