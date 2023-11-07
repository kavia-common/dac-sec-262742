/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2021 Liberty Global Service B.V.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <fstream>
#include <string>
#include <fcntl.h>
#include <glib.h>
#include <string.h>
#include <unistd.h>
#include <linux/limits.h>
#include <linux/loop.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include "mntfsimg.hpp"
#include "mntfsimg_log.hpp"

namespace mntfsimg
{
using DmCryptFunc = int (*)(const std::string&, const std::string&, const std::string&);

// Check if pathname belongs to loop device
// Verify by getting major number from sysfs
// pathname      - absolute pathname of device
// device_number - minor number if loop device
// Returns 1 => loop device, 0 => not loop device, -1 = error

static int IsLoopDevice(const std::string& pathname,
                        int* device_number)
{
    int rv = -1;

    // Extract device name from pathname & construct sysfs pathname
    std::string device_name = pathname.substr(pathname.find_last_of('/') + 1);
    std::string sysfs_pathname = "/sys/devices/virtual/block/" + device_name + "/dev";

    // Read major and minor numbers

    std::ifstream stream(sysfs_pathname.c_str());

    if (!stream.good())
    {
        Log::error("[%s,%d] '%s' cannot be opened", __FUNCTION__, __LINE__, sysfs_pathname.c_str());
    }
    else
    {
        //TODO: Size buffer for portability
        char buf[12];
        stream.getline(buf, sizeof buf);
        char* major_number_token = strtok(buf, ":");
        char* minor_number_token = strtok(NULL, ":");
        int major_number = atoi(major_number_token);
        int minor_number = atoi(minor_number_token);

        // TODO: Read major number for loop devices from /proc/devices
        if (major_number == 7)
        {
            rv = 1;
            *device_number = minor_number;
        }
        else
        {
            rv = 0;
        }

        stream.close();
    }

    return rv;
}

// Searches /etc/mtab for most recent source attached to target
// target - absolute pathname for target
// source - absolute pathname for source
// Returns 1 => target found, 0 => target not found, -1 => error

static int FindSource(const std::string& target,
                      std::string& source)
{
    int rv = -1;

    std::ifstream stream("/etc/mtab");

    if (!stream.good())
    {
        Log::error("[%s,%d] /etc/mtab: Cannot be opened", __FUNCTION__, __LINE__);
    }
    else
    {
        bool found = false;

        while (!stream.eof() && !stream.bad())
        {
            // Maximum combined size of source pathname, target pathname,
            // space separator and terminating null character
            char buf[2*PATH_MAX + 2];
            char* src = NULL;
            char* dst = NULL;
            stream.getline(buf, sizeof buf);

            if (((src = strtok(buf, " ")) != NULL) &&
                ((dst = strtok(NULL, " ")) != NULL) &&
                (strcmp(dst, target.c_str()) == 0))
            {
                found = true;
                source = src;
            }
        }

        rv = found ? 1 : 0;

        try
        {
            stream.close();
        }
        catch (...)
        {
            Log::warning("[%s,%d] /etc/mtab: Close failed", __FUNCTION__, __LINE__);
        }
    }

    return rv;
}

// Add loop device and associate with file
// file_path        - absolute pathname for file
// loop_device_path - absolute pathname for loop device
// Returns device number or -1 on error
 
static int AssociateLoopDevice(const std::string& file_path,
                               std::string& loop_device_path)
{
    int rv = -1;
    int loop_ctrl_fd = -1;
    int loop_device_number = -1;

    if ((loop_ctrl_fd = open("/dev/loop-control", O_RDWR)) == -1)
    {
        Log::error("[%s,%d] /dev/loop-control: %s", __FUNCTION__, __LINE__, strerror(errno));
    }
    else if ((loop_device_number = ioctl(loop_ctrl_fd, LOOP_CTL_GET_FREE)) == -1)
    {
        Log::error("[%s,%d] Could not find or allocate free loop device", __FUNCTION__, __LINE__);
    }
    else
    {
        int loop_device_fd = -1;
        int file_fd = -1;
        loop_device_path = "/dev/loop" + std::to_string(loop_device_number);

        if ((loop_device_fd = open(loop_device_path.c_str(), O_RDWR)) == -1)
        {
            Log::error("[%s,%d] %s: %s", __FUNCTION__, __LINE__, loop_device_path.c_str(), strerror(errno));
        }
        else if ((file_fd = open(file_path.c_str(), O_RDONLY)) == -1)
        {
            Log::error("[%s,%d] %s: %s", __FUNCTION__, __LINE__, file_path.c_str(), strerror(errno));
        }
        else if (ioctl(loop_device_fd, LOOP_SET_FD, file_fd) == -1)
        {
            Log::error("[%s, %d] Could not associate '%s' with '%s'", __FUNCTION__, __LINE__, file_path.c_str(), loop_device_path.c_str());
        }
        else
        {
            // Success
            Log::info("[%s,%d] '%s' associated with '%s'", __FUNCTION__, __LINE__, file_path.c_str(), loop_device_path.c_str());
            rv = loop_device_number;
        }

        if (rv == -1)
        {
            if (ioctl(loop_ctrl_fd, LOOP_CTL_REMOVE, loop_device_number) == -1)
            {
                Log::error("[%s,%d] Could not remove loop device", __FUNCTION__, __LINE__);
            }
        }

        if (loop_device_fd != -1)
        {
            close(loop_device_fd);
        }

        if (file_fd != -1)
        {
            close(file_fd);
        }
    }

    if (loop_ctrl_fd != -1)
    {
        close(loop_ctrl_fd);
    }

    return rv;
}

// Disassociate loop device from file and remove
// loop_device_number - device number (minor number) for loop device

static void DisassociateLoopDevice(int loop_device_number)
{
    int fd = -1;
    std::string loop_device_path = "/dev/loop" + std::to_string(loop_device_number);

    // Disassociate loop device from file

    if ((fd = open(loop_device_path.c_str(), O_RDWR)) == -1)
    {
        Log::error("[%s,%d] %s: %s", __FUNCTION__, __LINE__, loop_device_path.c_str(), strerror(errno));
    }
    else
    {
        if (ioctl(fd, LOOP_CLR_FD) == -1)
        {
            Log::error("[%s,%d] %s: %s", __FUNCTION__, __LINE__, loop_device_path.c_str(), strerror(errno));
        }

        close(fd);
    }

    // Remove loop device even if disassociate failed

    if ((fd = open("/dev/loop-control", O_RDWR)) == -1)
    {
        Log::error("[%s,%d] /dev/loop-control: %s", __FUNCTION__, __LINE__, strerror(errno));
    }
    else
    {
        if (ioctl(fd, LOOP_CTL_REMOVE, loop_device_number) != loop_device_number)
        {
            Log::error("[%s,%d] %s: %s", __FUNCTION__, __LINE__, loop_device_path.c_str(), strerror(errno));
        }

        close(fd);
    }
}

static int ExecCommand(const std::string& command)
{
    char* cmd = const_cast<char*>(command.c_str());
    Log::info("%s: '%s'", __FUNCTION__, cmd);
    int rv = system(cmd);

    if (rv != -1)
    {
        if (WIFEXITED(rv))
        {
            if (WEXITSTATUS(rv) == 0)
            {
                Log::info("%s: '%s' returned success\n", __FUNCTION__, cmd);
            }
            else
            {
                Log::error("%s: '%s' returned error: %d\n", __FUNCTION__, cmd, WEXITSTATUS(rv));
            }
        }

        if (WIFSIGNALED(rv))
        {
            Log::error("%s: '%s' terminated with signal (%d), '%s'\n", __FUNCTION__, cmd, WTERMSIG(rv), strsignal(WTERMSIG(rv)));
        }

        if (WIFSTOPPED(rv))
        {
            Log::error("%s: '%s' stopped with signal (%d) '%s'\n", __FUNCTION__, cmd, WSTOPSIG(rv), strsignal(WSTOPSIG(rv)));
        }
    }
    else
    {
        Log::error("%s: '%s' returned status: %d, error: '%s'\n", __FUNCTION__, cmd, rv, strerror(errno));
    }

    return rv;
}

// Creates dm-verity mapping
// device            - absolute pathname for loop device
// roothash          - dm-verity roothash
// hash_offset       - dm-verity hash offset
// ignore_corruption - use --ignore-corruption option in veritysetup command
// name              - dm-verity mapping name

static int CreateDmVerityMapping(const std::string& device,
                                 const std::string& roothash,
                                 const uint64_t hash_offset,
                                 const bool ignore_corruption,
                                 const std::string& name)
{
    std::string command = "/usr/sbin/veritysetup create "
                          + name + " "
                          + device + " "
                          + device + " "
                          + roothash + " "
                          + "--hash-offset=" + std::to_string(hash_offset)
                          + " --verbose --debug";

    if (ignore_corruption)
    {
        command += " --ignore-corruption";
    }

    return ExecCommand(command);
}

// Removes dm-verity mapping
// name - dm-verity mapping name

static int DestroyDmVerityMapping(const std::string& name)
{
    // Ignore if dm-verity name is not defined
    if (name.empty())
    {
        return 0;
    }

    std::string command = "/usr/sbin/veritysetup remove " + name + " --verbose --debug";
    return ExecCommand(command);
}

// Creates dm-crypt mapping
// device - absolute pathname for device
// key    - private key
// name   - dm-crypt mapping name

static int CreateDmCryptMapping(const std::string& device,
                                const std::string& key,
                                const std::string& name)
{
    std::string command = "/bin/echo \""
                          + key
                          + "\" | /usr/sbin/cryptsetup luksOpen "
                          + device + " "
                          + name
                          + " --verbose --debug";

    return ExecCommand(command);
}

#ifdef AMI_ENABLED
// Creates dm-crypt mapping; decrypts key using KWK & gencert
// device    - absolute pathname for device
// kwkparams - comma-separated list of key file and KWK Id in gencert-ready format
// name      - dm-crypt mapping name

static int CreateDmCryptMappingKwk(const std::string& device,
                                   const std::string& kwkparams,
                                   const std::string& name)
{
    std::string command = "/usr/bin/gencert --decrypt "
                          + kwkparams
                          + " | /usr/sbin/cryptsetup luksOpen "
                          + device + " "
                          + name
                          + " --verbose --debug";

    return ExecCommand(command);
}
#endif

// Removes dm-crypt mapping
// name - dm-crypt mapping name

static int DestroyDmCryptMapping(const std::string& name)
{
    // Ignore if dm-crypt name is not defined
    if (name.empty())
    {
        return 0;
    }

    std::string command = "/usr/sbin/cryptsetup luksClose " + name + " --verbose --debug";
    return ExecCommand(command);
}

// Map mount options to mount flags

static unsigned long SetMountFlags(const std::string& options)
{
    unsigned long flags = MS_RDONLY;
    size_t start_pos = 0;
    size_t comma_pos = 0;

    do
    {
        std::string token;
        comma_pos = options.find_first_of(",", start_pos);

        if (comma_pos != std::string::npos)
        {
            token = options.substr(start_pos, comma_pos - start_pos);
            start_pos = comma_pos + 1;
        }
        else
        {
            token = options.substr(start_pos);
        }

        if (token == "ro")
        {
            flags |= MS_RDONLY;
        }
        else if (token == "nodev")
        {
            flags |= MS_NODEV;
        }
        else if (token == "nosuid")
        {
            flags |= MS_NOSUID;
        }
        else if (token == "noexec")
        {
            flags |= MS_NOEXEC;
        }
        else
        {
            Log::warning("Unhandled mount option: \'%s\'", token.c_str());
        }
    }
    while (comma_pos != std::string::npos);

    return flags;
}

static MntFsImgResult MountImageCore(const std::string& image,
                                     const std::string& target,
                                     const std::string& options,
                                     const std::string& dm_verity_name,
                                     const std::string& roothash,
                                     const uint64_t hash_offset,
                                     const bool ignore_corruption,
                                     const std::string& dm_crypt_name,
                                     const DmCryptFunc dm_crypt_func,
                                     const std::string& dm_crypt_arg)
{
    Log::info("[%s,%d] %s,%s,%s,%s", __FUNCTION__, __LINE__, image.c_str(), target.c_str(), dm_verity_name.c_str(), dm_crypt_name.c_str());

    int loop_device_number = -1;
    std::string device = image;
    std::string loop_device_path;
    std::string source;

    // If mount already exists for requested target

    if (FindSource(target, source) == 1)
    {
        Log::warning("[%s,%d] %s: Already mounted", __FUNCTION__, __LINE__, image.c_str());
        return MntFsImgResult::SourceAttached;
    }

    // If dm-verity in use, create mapping

    if (!dm_verity_name.empty())
    {
        if (CreateDmVerityMapping(device, roothash, hash_offset, ignore_corruption, dm_verity_name) != 0)
        {
            Log::error("[%s,%d] %s: Could not create dm-verity mapping", __FUNCTION__, __LINE__, image.c_str());
            return MntFsImgResult::DmVerityError;
        }

        device = "/dev/mapper/" + dm_verity_name;
    }

    // If dm-crypt in use, create mapping

    if (!dm_crypt_name.empty())
    {
        if (dm_crypt_func(device, dm_crypt_arg, dm_crypt_name) != 0)
        {
            Log::error("[%s,%d] %s: Could not create dm-crypt mapping", __FUNCTION__, __LINE__, image.c_str());
            DestroyDmVerityMapping(dm_verity_name);
            return MntFsImgResult::DmCryptError;
        }

        device = "/dev/mapper/" + dm_crypt_name;
    }

    if (dm_verity_name.empty() && dm_crypt_name.empty())
    {
        // Add loop device and associate with filesystem image

        if ((loop_device_number = AssociateLoopDevice(image, loop_device_path)) == -1)
        {
            Log::error("[%s,%d] %s: Could not add or associate loop device", __FUNCTION__, __LINE__, image.c_str());
            return MntFsImgResult::LoopDeviceError;
        }

        device = loop_device_path;
    }

    // Mount device at target

    unsigned long mountflags = SetMountFlags(options);

    if (mount(device.c_str(), target.c_str(), "squashfs", mountflags, NULL) == -1)
    {
        Log::error("[%s,%d] %s,%s: %s", __FUNCTION__, __LINE__, device.c_str(), target.c_str(), strerror(errno));

        if (dm_verity_name.empty() && dm_crypt_name.empty())
        {
            DisassociateLoopDevice(loop_device_number);
        }
        else
        {
            DestroyDmCryptMapping(dm_crypt_name);
            DestroyDmVerityMapping(dm_verity_name);
        }

        return MntFsImgResult::MountError;
    }

    return MntFsImgResult::Success;
}

MntFsImgResult ImageMounter::MountImage(const std::string& image,
                                        const std::string& target,
                                        const std::string& options,
                                        const std::string& dm_verity_name,
                                        const std::string& roothash,
                                        const uint64_t hash_offset,
                                        const bool ignore_corruption,
                                        const std::string& dm_crypt_name,
                                        const std::string& key)
{
    return MountImageCore(image,
                          target,
                          options,
                          dm_verity_name,
                          roothash,
                          hash_offset,
                          ignore_corruption,
                          dm_crypt_name,
                          CreateDmCryptMapping,
                          key);
}

#ifdef AMI_ENABLED
MntFsImgResult ImageMounter::MountImageKwk(const std::string& image,
                                           const std::string& target,
                                           const std::string& options,
                                           const std::string& dm_verity_name,
                                           const std::string& roothash,
                                           const uint64_t hash_offset,
                                           const bool ignore_corruption,
                                           const std::string& dm_crypt_name,
                                           const std::string& kwkparams)
{
    return MountImageCore(image,
                          target,
                          options,
                          dm_verity_name,
                          roothash,
                          hash_offset,
                          ignore_corruption,
                          dm_crypt_name,
                          CreateDmCryptMappingKwk,
                          kwkparams);
}
#endif

MntFsImgResult ImageMounter::UnmountImage(const std::string& target,
                                          const std::string& dm_verity_name,
                                          const std::string& dm_crypt_name)
{
    Log::info("[%s,%d] %s,%s,%s", __FUNCTION__, __LINE__, target.c_str(), dm_verity_name.c_str(), dm_crypt_name.c_str());

    std::string source;
    int rv = FindSource(target, source);

    if (rv == -1)
    {
        Log::error("[%s,%d] %s: Source undetermined", __FUNCTION__, __LINE__, target.c_str());
        return MntFsImgResult::SourceUndetermined;
    }

    if (rv == 0)
    {
        Log::error("[%s,%d] %s: Target not found", __FUNCTION__, __LINE__, target.c_str());
        return MntFsImgResult::TargetNotFound;
    }

    if (umount(target.c_str()) == -1)
    {
        Log::error("[%s,%d] %s: %s", __FUNCTION__, __LINE__, target.c_str(), strerror(errno));
        return MntFsImgResult::UnmountError;
    }

    if (dm_verity_name.empty() && dm_crypt_name.empty())
    {
        // No dm-verity and no dm-crypt, find loop device attached to target

        int loop_device_number = -1;

        if (IsLoopDevice(source, &loop_device_number) == 1)
        {
            DisassociateLoopDevice(loop_device_number);
        }
    }
    else
    {
        DestroyDmCryptMapping(dm_crypt_name);
        DestroyDmVerityMapping(dm_verity_name);
    }

    return MntFsImgResult::Success;
}

void ImageMounter::MonitorCallback(const gchar* devname, void* user_data)
{
    ImageMounter* self = static_cast<ImageMounter*>(user_data);
    self->m_callback(devname, self->m_user_data);
}
} // namespace mntfsimg

