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

#ifndef MNTFSIMG_HPP_
#define MNTFSIMG_HPP_

#include <string>
#include "mntfsimg_monitor.hpp"

namespace mntfsimg
{
using DmVerityErrorCb = void (*)(const char* device, void* user_data);

enum class MntFsImgResult
{
    Success,            // Filesystem image was mounted or un-mounted
    SourceUndetermined, // Could not determine if source already attached to target
    SourceAttached,     // File or device already attached to target
    TargetNotFound,     // No file or device attached to target
    LoopDeviceError,    // Loop device could not be associated or disassociated
    DmVerityError,      // Non-specific dm-verity failure
    DmCryptError,       // Non-specific dm-crypt failure
    MountError,         // mount system call failed
    UnmountError        // umount system call failed
};

class ImageMounter
{
public:
    ImageMounter(DmVerityErrorCb callback = NULL, void* user_data = NULL):
        m_callback(callback),
        m_user_data(user_data),
        m_monitor(MonitorCallback, this)
    {}

    ~ImageMounter() = default;
    ImageMounter(const ImageMounter&) = delete;
    ImageMounter& operator=(const ImageMounter&) = delete;

// Mounts a filesystem image which may be protected using dm-verity or
// dm-crypt, neither or both. dm-verity protection is defined by the
// roothash and hash offset. dm-crypt protection is defined by a private key.
//
// image             - absolute pathname for filesystem image
// target            - mountpoint
// options           - mount options
// dm_verity_name    - dm-verity mapping name (empty if no dm-verity)
// roothash          - roothash for dm-verity
// hash_offset       - hash offset for dm-verity
// ignore_corruption - use --ignore-corruption option in veritysetup
// dm_crypt_name     - dm-crypt mapping name (empty if no dm-crypt)
// key               - private key for dm-crypt 

MntFsImgResult MountImage(const std::string& image,
                          const std::string& target,
                          const std::string& options,
                          const std::string& dm_verity_name,
                          const std::string& roothash,
                          const uint64_t hash_offset,
                          const bool ignore_corruption,
                          const std::string& dm_crypt_name,
                          const std::string& key);

#ifdef AMI_ENABLED
// Mounts a filesystem image which may be protected using dm-verity or
// dm-crypt, neither or both. dm-verity protection is defined by the
// roothash and hash offset. dm-crypt protection is defined by a private key
// which is encrypted with a KWK and stored in a key file.
//
// image             - absolute pathname for filesystem image
// target            - mountpoint
// options           - mount options
// dm_verity_name    - dm-verity mapping name (empty if no dm-verity)
// roothash          - roothash for dm-verity
// hash_offset       - hash offset for dm-verity
// ignore_corruption - use --ignore-corruption option in veritysetup
// dm_crypt_name     - dm-crypt mapping name (empty if no dm-crypt)
// kwkparams         - comma-separated list of key file and KWK Id

MntFsImgResult MountImageKwk(const std::string& image,
                             const std::string& target,
                             const std::string& options,
                             const std::string& dm_verity_name,
                             const std::string& roothash,
                             const uint64_t hash_offset,
                             const bool ignore_corruption,
                             const std::string& dm_crypt_name,
                             const std::string& kwkparams);
#endif

// Umounts a filesystem image which may be protected using dm-verity or
// dm-crypt, neither or both. The dm-verity and dm-crypt mapping names
// must be those supplied by the client when the filesystem image was mounted.
//
// target         - mountpoint for filesystem image
// dm_verity_name - dm-verity mapping name (empty if no dm-verity)
// dm_crypt_name  - dm-crypt mapping name (empty if no dm-crypt)

MntFsImgResult UnmountImage(const std::string& target,
                            const std::string& dm_verity_name,
                            const std::string& dm_crypt_name);

private:
    static void MonitorCallback(const gchar* devname, void* user_data);
    DmVerityErrorCb m_callback;
    void* m_user_data;
    DmVerityMonitor m_monitor;
};
} // namespace mntfsimg

#endif // #ifndef MNTFSIMG_HPP_

