cmake_minimum_required(VERSION 3.25)
project(YurOTS VERSION 0.10.2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

option(YUROTS_MYSQL "Build the MySQL/MariaDB account and player backend" ON)
option(YUROTS_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(YUROTS_WERROR "Treat compiler warnings as errors (CI; the code builds without warnings on GCC 14)" OFF)

find_package(PkgConfig REQUIRED)
find_package(Threads REQUIRED)
find_package(LibXml2 REQUIRED)
pkg_check_modules(CRYPTO REQUIRED IMPORTED_TARGET libcrypto>=3)
pkg_check_modules(LUA REQUIRED IMPORTED_TARGET lua5.4)

file(GLOB YUROTS_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/source/*.cpp)
add_executable(yurots ${YUROTS_SOURCES})
target_compile_definitions(yurots PRIVATE YUR_VERSION="${PROJECT_VERSION}")

# Feature switches from the original Dev-C++ project (otserv.dev)
target_compile_definitions(yurots PRIVATE
  TLM_BUY_SELL TLM_SERVER_SAVE TLM_HOUSE_SYSTEM BDB_UTEVO_LUX WOLV_LOAD_NPC BD_HOUSE_WINDOW
  TR_ANTI_AFK ELEM_VIP_LIST TR_SUMMONS TRS_GM_INVISIBLE TLM_SKULLS_PARTY BRN_EXIVA SD_BURST_ARROW
  BDB_REPLACE_SPEARS BD_ITEM_LOOK SM_RELOAD_CONFIG JD_DEATH_LIST CT_EXANI_TERA CVS_DAY_CYCLE
  TJ_MONSTER_BLOOD JD_WANDS __DEBUG_PLAYERS__
  YUR_CVS_MODS YUR_ICE_RAPIER YUR_AOL YUR_LOGIN_QUEUE YUR_MULTIPLIERS YUR_BOH YUR_NPC_EXT
  YUR_GUILD_SYSTEM YUR_CMD_EXT YUR_ITEM_EXT YUR_ACT_EXT YUR_NO_MONSTER_HEAL YUR_PVP_ARENA
  YUR_RINGS_AMULETS YUR_CONFIG_CAP YUR_FIGHT_MODE YUR_READABLES YUR_LEARN_SPELLS YUR_HEAL_EXHAUST
  YUR_SHUTDOWN YUR_ROOKGARD YUR_LIGHT_ITEM YUR_CLEAN_MAP YUR_GM_LOOK YUR_HIGH_LEVELS
  YUR_PREMIUM_PROMOTION YUR_INVISIBLE YUR_DRAINS YUR_BUILTIN_AAC
)

target_compile_options(yurots PRIVATE -Wall -Wextra -Wno-unused-parameter)
if(YUROTS_WERROR)
  target_compile_options(yurots PRIVATE -Werror)
endif()
target_link_libraries(yurots PRIVATE LibXml2::LibXml2 PkgConfig::LUA PkgConfig::CRYPTO Threads::Threads)

if(YUROTS_MYSQL)
  pkg_check_modules(MARIADB REQUIRED IMPORTED_TARGET libmariadb)
  target_compile_definitions(yurots PRIVATE __USE_MYSQL__)
  target_link_libraries(yurots PRIVATE PkgConfig::MARIADB)
endif()

if(YUROTS_SANITIZE)
  target_compile_options(yurots PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer)
  target_link_options(yurots PRIVATE -fsanitize=address,undefined)
endif()

install(TARGETS yurots RUNTIME DESTINATION bin)
