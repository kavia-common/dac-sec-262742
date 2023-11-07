#!/bin/sh
#
# If not stated otherwise in this file or this component's LICENSE file the
# following copyright and licenses apply:
#
# Copyright 2021 Liberty Global Service B.V.
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
# http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
#

INFILE="./libmntfsimg_tst.in"
OUTFILE="./libmntfsimg_tst.out"
SQUASHFS_IMAGE="./libmntfsimg_tst_squashfs.img"
DM_VERITY_IMAGE="./libmntfsimg_tst_dmverity.img"
BAD_DM_VERITY_IMAGE="./libmntfsimg_tst_dmverity_bad.img"
DM_CRYPT_IMAGE="./libmntfsimg_tst_dmcrypt.img"
CONF_FILE="./libmntfsimg_tst.conf"
TMPDIR="/tmp/libmntfsimg_tst"
TARGET="${TMPDIR}/mnt"
PLAINTEXT_KEYFILE="./plain.key"
BASENAME=$(echo -n "${TARGET}" | openssl dgst -sha1 | cut -d' ' -f2 | tr '[:lower:]' '[:upper:]')
echo "${BASENAME}"

# Create squashfs filesystem image

if [ -f ${INFILE} ]; then
    rm ${INFILE}
fi

if [ -f ${SQUASHFS_IMAGE} ]; then
    rm ${SQUASHFS_IMAGE}
fi

if [ -f ${DM_VERITY_IMAGE} ]; then
    rm ${DM_VERITY_IMAGE}
fi

if [ -f ${DM_CRYPT_IMAGE} ]; then
    rm ${DM_CRYPT_IMAGE}
fi

if [ -f ${CONF_FILE} ]; then
    rm ${CONF_FILE}
fi

openssl rand -base64 -out ${INFILE} 4000
mksquashfs ${INFILE} ${SQUASHFS_IMAGE} -noappend

create_dm_verity_image()
{
    IMAGE_SIZE=$(stat --printf="%s" ${DM_VERITY_IMAGE})
    OUTPUT=$(veritysetup format ${DM_VERITY_IMAGE} ${DM_VERITY_IMAGE} --hash-offset=${IMAGE_SIZE} --debug --verbose)
    ROOTHASH=$(echo "${OUTPUT}" | grep "Root hash" | cut -f 2)

    # NASC restrictions prevent veritysetup being executed directly from ssh
    # Therefore it needs to be executed from a systemd service
    # Parameters such as roothash are passed to the service via an environment file (libmntfsimg_tst.conf)

    echo "ROOTHASH=${ROOTHASH}" >> ${CONF_FILE}
    echo "HASH_OFFSET=${IMAGE_SIZE}" >> ${CONF_FILE}
    echo "DM_VERITY_NAME=vdev" >> ${CONF_FILE}
}

create_dm_crypt_image()
{
    local SOURCE_IMAGE=${1}

    # Generate encryption key
    openssl rand -hex 32 | tr -d '\n' > ${PLAINTEXT_KEYFILE}

    # Encrypt image
    #TMPWORKDIR=$(mktemp -d)
    #pushd ${TMPWORKDIR}
    onemw-encrypt-image ${SOURCE_IMAGE} 1 aes-xts-plain64 sha256 < ${PLAINTEXT_KEYFILE}
    #popd
    #rm -rf ${TMPWORKDIR}
    cp ${SOURCE_IMAGE}.enc ${DM_CRYPT_IMAGE}

    KEY=$(cat ${PLAINTEXT_KEYFILE})
    echo "KEY=${KEY}" > ${CONF_FILE}
    echo "DM_CRYPT_NAME=cdev" >> ${CONF_FILE}
}

clean_stb_and_host()
{
    if [[ `ssh ${1} test -d "/tmp/libmntfsimg_tst/" && echo exists` ]]; then
        ssh ${1} -T 'rm -rf /tmp/libmntfsimg/'
    fi

    ssh ${1} -T 'mkdir -p /tmp/libmntfsimg_tst/mnt/'
    scp mntfsimg_test_mount.service ${1}://tmp/libmntfsimg_tst
    scp mntfsimg_test_unmount.service ${1}://tmp/libmntfsimg_tst
    ssh ${1} -T 'dbus-send --system --dest=org.freedesktop.systemd1 --type=method_call --print-reply /org/freedesktop/systemd1 org.freedesktop.systemd1.Manager.LinkUnitFiles array:string:"/tmp/libmntfsimg_tst/mntfsimg_test_mount.service" boolean:true boolean:false'
    ssh ${1} -T 'dbus-send --system --dest=org.freedesktop.systemd1 --type=method_call --print-reply /org/freedesktop/systemd1 org.freedesktop.systemd1.Manager.LinkUnitFiles array:string:"/tmp/libmntfsimg_tst/mntfsimg_test_unmount.service" boolean:true boolean:false'

    if [ -f ${CONF_FILE} ]; then
       rm ${CONF_FILE}
    fi

    if [ -f ${OUTFILE} ]; then
        rm ${OUTFILE}
    fi
}

do_unmount()
{
    echo "DM_VERITY_NAME=${2}" > ${CONF_FILE}
    echo "DM_CRYPT_NAME=${3}" >> ${CONF_FILE}
    scp ${CONF_FILE} ${1}://tmp/libmntfsimg_tst/
    ssh ${1} -T 'systemctl start mntfsimg_test_unmount'
}

check_mount()
{
    scp ${1}://tmp/libmntfsimg_tst/mnt/libmntfsimg_tst.in ${OUTFILE}
    diff ${INFILE} ${OUTFILE}

    if [ $? -ne 0 ]; then
        echo "Test ${2}: Mount Not OK"
    else
        echo "Test ${2}: Mount OK"
    fi
}

check_unmount()
{
    if [[ `ssh ${1} test -f "/tmp/libmntfsimg_tst/libmntfsimg_tst.in" && echo exists` ]]; then
        echo "Test ${2}: Unmount Not OK"
    else
        echo "Test ${2}: Unmount OK"
    fi
}

# Test 1 - No dm-verity, no dm-crypt
test1()
{
    clean_stb_and_host ${1}
    scp ${SQUASHFS_IMAGE} ${1}://tmp/libmntfsimg_tst/
    ssh ${1} -T '/usr/bin/mntfsimg_test mount /tmp/libmntfsimg_tst/libmntfsimg_tst_squashfs.img /tmp/libmntfsimg_tst/mnt'
    check_mount ${1} 1
    do_unmount ${1} "" ""
    check_unmount ${1} 1
}

# Test 2 - dm-verity only
test2()
{
    clean_stb_and_host ${1}
    cp ${SQUASHFS_IMAGE} ${DM_VERITY_IMAGE}
    create_dm_verity_image
    echo "IMAGE=/tmp/libmntfsimg_tst/libmntfsimg_tst_dmverity.img" >> ${CONF_FILE}
    echo "TARGET=/tmp/libmntfsimg_tst/mnt" >> ${CONF_FILE}
    scp ${DM_VERITY_IMAGE} ${1}://tmp/libmntfsimg_tst/
    scp ${CONF_FILE} ${1}://tmp/libmntfsimg_tst/
    ssh ${1} -T 'systemctl start mntfsimg_test_mount'
    check_mount ${1} 2
    do_unmount ${1} "vdev" ""
    check_unmount ${1} 2

    # Check that dm-verity device is removed
    if [[ `ssh ${1} test -e "/dev/mapper/v18C0BF435018F7C055540379DA610FAA7C2E22EA" && echo exists` ]]; then
        echo "Test 2: dm-verity device exists after un-mount"
    fi
    
}

# Test 3 - dm-crypt only
test3()
{
    clean_stb_and_host ${1}
    cp ${SQUASHFS_IMAGE} ${DM_CRYPT_IMAGE}
    create_dm_crypt_image ${SQUASHFS_IMAGE}
    echo "IMAGE=/tmp/libmntfsimg_tst/libmntfsimg_tst_dmcrypt.img" >> ${CONF_FILE}
    echo "TARGET=/tmp/libmntfsimg_tst/mnt" >> ${CONF_FILE}
    scp ${DM_CRYPT_IMAGE} ${1}://tmp/libmntfsimg_tst/
    scp libmntfsimg_tst.conf ${1}://tmp/libmntfsimg_tst/
    ssh ${1} -T 'systemctl start mntfsimg_test_mount'
    check_mount ${1} 3
    do_unmount ${1} "" "cdev"
    check_unmount ${1} 3
}

# Test 4 - Both dm-verity & dm-crypt
test4()
{
    clean_stb_and_host ${1}
    cp ${SQUASHFS_IMAGE} ${DM_CRYPT_IMAGE}
    create_dm_crypt_image ${SQUASHFS_IMAGE}
    cp ${DM_CRYPT_IMAGE} ${DM_VERITY_IMAGE}
    create_dm_verity_image
    echo "IMAGE=/tmp/libmntfsimg_tst/libmntfsimg_tst_dmverity.img" >> ${CONF_FILE}
    echo "TARGET=/tmp/libmntfsimg_tst/mnt" >> ${CONF_FILE}
    scp ${DM_VERITY_IMAGE} ${1}://tmp/libmntfsimg_tst/
    scp ${CONF_FILE} ${1}://tmp/libmntfsimg_tst/
    ssh ${1} -T 'systemctl start mntfsimg_test_mount'
    check_mount ${1} 4
    do_unmount ${1} vdev cdev
    check_unmount ${1} 4
}

# Test 5 - dm-verity only with corruption
test5()
{
    clean_stb_and_host ${1}
    cp ${SQUASHFS_IMAGE} ${DM_VERITY_IMAGE}
    create_dm_verity_image
    # Corrupt image
    python -c 'open("libmntfsimg_tst_dmverity_bad.img", "wb").write( "\xaa" + open("libmntfsimg_tst_dmverity.img", "rb").read()[1:] )'
    mv ./libmntfsimg_tst_dmverity_bad.img ${DM_VERITY_IMAGE}
    echo "IMAGE=/tmp/libmntfsimg_tst/libmntfsimg_tst_dmverity.img" >> ${CONF_FILE}
    echo "TARGET=/tmp/libmntfsimg_tst/mnt" >> ${CONF_FILE}
    scp ${DM_VERITY_IMAGE} ${1}://tmp/libmntfsimg_tst/
    scp ${CONF_FILE} ${1}://tmp/libmntfsimg_tst/
    ssh ${1} -T 'systemctl start mntfsimg_test_mount'
    check_mount ${1} 5
    #do_unmount ${1} "vdev" ""
    #check_unmount ${1} 2
}

test1 ${1}
test2 ${1}
test3 ${1}
test4 ${1}
test5 ${1}
