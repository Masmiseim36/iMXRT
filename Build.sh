#!/bin/bash

CROSSBUILD="bin/crossbuild"

if [ "$#" -gt 0 ]; then
	CROSSWORKS_PATH="$1"

	if [ ! -d "$CROSSWORKS_PATH" ]; then
		echo "Error: '$CROSSWORKS_PATH' is not a valid directory." >&2
		exit 1
	fi

	if [ -x "$CROSSWORKS_PATH/bin/crossbuild" ]; then
		CROSSBUILD="$CROSSWORKS_PATH/bin/crossbuild"
	elif [ -x "$CROSSWORKS_PATH/bin/crossbuild.exe" ]; then
		CROSSBUILD="$CROSSWORKS_PATH/bin/crossbuild.exe"
	else
		echo "Error: '$CROSSWORKS_PATH' is not a valid CrossWorks installation." >&2
		exit 1
	fi
else
    echo "Using default CrossWorks path: $CROSSBUILD"
    CROSSBUILD="C:/Program Files/Rowley CrossWorks for ARM 5.6/bin/crossbuild.exe"
fi

# Absolute path to this script, e.g. /home/user/bin/foo.sh
SCRIPT=$(readlink -f "$0")
# Absolute path this script is in, thus /home/user/bin
SCRIPTPATH=$(dirname "$SCRIPT")
echo "$SCRIPTPATH"



"$CROSSBUILD" -rebuild -batch "${SCRIPTPATH}/targets/iMXRT/Loader2/Loader.hzp"

# Clean generated files.
find . -type f -name '*.bak' -delete
rm -rf -- "./targets/iMXRT/Loader2/out"
rm -f -- "./targets/iMXRT/Loader2/"*_Debug.elf "./targets/iMXRT/Loader2/"*.map
rm -f -- "./targets/iMXRT/Loader2/"*.map "./targets/iMXRT/Loader2/"*.ind
rm -f -- "./targets/iMXRT/Loader2/"*.ld "./targets/iMXRT/Loader2/"*_Debug.elf
rm -f -- "./targets/iMXRT/Loader2/"*_lto.txt

"$CROSSBUILD" -rebuild -config "Common" -project "iMXRT" "${SCRIPTPATH}/iMXRT.hzp"
