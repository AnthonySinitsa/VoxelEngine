# Turns files into a C++ source file, so that they end up inside the program.
# Run by the build: cmake -DROOT=<project root> -DLIST=<file with one path per line>
#                         -DOUTPUT=<file.cpp> -P EmbedFiles.cmake

file(STRINGS "${LIST}" PATHS)

set(ARRAYS "")
set(TABLE "")
set(COUNT 0)
foreach(PATH ${PATHS})
    # "0a1b..." becomes "0x0a,0x1b,..."
    file(READ "${ROOT}/${PATH}" BYTES HEX)
    string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," BYTES "${BYTES}")
    string(APPEND ARRAYS "static const unsigned char FILE_${COUNT}[] = {${BYTES}};\n")
    string(APPEND TABLE "    {\"${PATH}\", FILE_${COUNT}, sizeof(FILE_${COUNT})},\n")
    math(EXPR COUNT "${COUNT} + 1")
endforeach()

file(WRITE "${OUTPUT}" "// Written by cmake/EmbedFiles.cmake, don't edit
#include \"Targets/Installed/EmbeddedFiles.h\"

namespace vge {

${ARRAYS}
const EmbeddedFile EMBEDDED_FILES[] = {
${TABLE}};
const size_t EMBEDDED_FILE_COUNT = ${COUNT};

}  // namespace vge
")
