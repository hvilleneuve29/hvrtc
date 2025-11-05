DESCRIPTION = "Tool to configure/query RTC devices"
LICENSE = "GPL-2.0-or-later"
LIC_FILES_CHKSUM = "file://${COREBASE}/bitbake/doc/COPYING.GPL;md5=751419260aa954499f7abaabaa882bbe"

PV = "0.0.1"

SRCBRANCH = "master"
SRCREV = "${AUTOREV}"
SRC_URI = "git://git.hugovil.com/git/hvrtc.git;protocol=http;branch=${SRCBRANCH}"

S = "${WORKDIR}/git"

inherit autotools pkgconfig

do_configure:prepend() {
    saved_dir=$(pwd)
    cd ${S}; ./autogen.sh
    cd ${saved_dir}
}
