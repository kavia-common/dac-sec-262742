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

#include <iostream>
#include <string>
#include <getopt.h>
#include <string.h>
#include <unistd.h>
#include "mntfsimg.hpp"
#include "mntfsimg_log.hpp"

void DmVerityErrorCallback(const char* device,
                           void* user_data)
{
    std::cout << "dm-verity error detected on device" << device << std::endl;
}

int main(int argc, char* argv[])
{
    mntfsimg::Log::init();
    mntfsimg::ImageMounter mounter(DmVerityErrorCallback);

    struct option long_options[] =
    {
        {"options",        required_argument, NULL, 1}, 
        {"dm_verity_name", required_argument, NULL, 2}, 
        {"roothash",       required_argument, NULL, 3}, 
        {"hash_offset",    required_argument, NULL, 4}, 
        {"dm_crypt_name",  required_argument, NULL, 5}, 
        {"key",            required_argument, NULL, 6}, 
        {0,                0,                 0,    0}
    };  

    int c = -1; 
    int option_index = 0;
    uint64_t hash_offset = 0;
    std::string image;
    std::string target;
    std::string options;
    std::string dm_verity_name;
    std::string roothash;
    std::string dm_crypt_name;
    std::string key;

    while ((c = getopt_long(argc, argv, ":", long_options, &option_index)) != -1)
    {
        switch (c)
        {
            case 1:
                std::cout << "--options=" << optarg << std::endl;
                options = optarg;
                break;
            case 2:
                std::cout << "--dm_verity_name=" << optarg << std::endl;
                dm_verity_name = optarg;
                break;
            case 3:
                std::cout << "--roothash=" << optarg << std::endl;
                roothash = optarg;
                break;
            case 4:
                std::cout << "--hash_offset=" << optarg << std::endl;
                hash_offset = strtoull(optarg, NULL, 10);
                break;
            case 5:
                std::cout << "--dm_crypt_name=" << optarg << std::endl;
                dm_crypt_name = optarg;
                break;
            case 6:
                std::cout << "--key=" << optarg << std::endl;
                key= optarg;
                break;
            case ':':
                std::cerr << "Missing argument" << std::endl;
                break;
            default:
                std::cerr << "Unrecognised option" << std::endl;
                break;
        }
    }

    if (optind >= argc)
    {
        std::cerr << "Usage: mntfsimg_test [OPTIONS] {mount IMAGE TARGET|unmount TARGET}" << std::endl;
        exit(EXIT_FAILURE);
    }

    if (strcmp(argv[optind], "mount") == 0)
    {
        if (optind > argc - 2)
        {
            std::cerr << "Usage: mntfsimg_test [OPTIONS] {mount IMAGE TARGET|unmount TARGET}" << std::endl;
            exit(EXIT_FAILURE);
        }

        image = argv[++optind];
        target = argv[++optind];
        mounter.MountImage(image, target, options, dm_verity_name, roothash, hash_offset, false, dm_crypt_name, key);
        sleep(1);
    }
    else if (strcmp(argv[optind], "unmount") == 0)
    {
        if (optind > argc - 1)
        {
            std::cerr << "Usage: mntfsimg_test [OPTIONS] {mount IMAGE TARGET|unmount TARGET}" << std::endl;
            exit(EXIT_FAILURE);
        }

        target = argv[++optind];
        mounter.UnmountImage(target, dm_verity_name, dm_crypt_name);
    }
    else
    {
        std::cerr << "Usage: mntfsimg_test [OPTIONS] {mount IMAGE TARGET|unmount TARGET}" << std::endl;
        exit(EXIT_FAILURE);
    }

    return 0;
}

