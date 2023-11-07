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

#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <mutex>
#include <stdexcept>
#include <string>
#include <thread>
#include <glib.h>
#include <glib-object.h>
#include <gudev/gudev.h>
#include <libdevmapper.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/sysmacros.h>
#include "mntfsimg_log.hpp"
#include "mntfsimg_monitor.hpp"

namespace mntfsimg
{
// Parses /proc/devices to get major number for device mapper devices
int GetDeviceMapperMajorNumber()
{
    int major_number = -1;
    FILE* fp = NULL;
    char line[128];
    const char filename[] = "/proc/devices";
    const char devtype[] = "device-mapper";

    if ((fp = fopen(filename, "r")) == NULL)
    {
        Log::error("[%s,%d] %s: %s", __FUNCTION__, __LINE__, filename, strerror(errno));
    }
    else
    {
        char* s = NULL;

        do
        {
            if ((s = fgets(line, sizeof line, fp)) != NULL)
            {
                char* separator = strrchr(line, ' ');

                if ((separator != NULL) && (strncmp(separator + 1, devtype, strlen(devtype)) == 0))
                {
                    *separator = '\0';
                    major_number = strtol(line, NULL, 10);
                    Log::info("[%s,%d] Major number: %d", __FUNCTION__, __LINE__, major_number);
                    break;
                }
            }
        }
        while (s != NULL);

        fclose(fp);
    }

    return major_number;
}

// Maps the /dev/dm-N device node to /dev/mapper device node
int GetDmName(const char* kernel_name,
              char* dm_name,
              size_t dm_name_sz)
{
    int rv = -1;
    char* separator = NULL;

    // Extract device minor number
    if ((separator = strrchr(const_cast<char*>(kernel_name), '-')) == NULL)
    {
        Log::error("[%s,%d] %s: Unrecognised format", __FUNCTION__, __LINE__, kernel_name);
    }
    else
    {
        int major_number = -1;
        int minor_number = strtol(separator + 1, NULL, 10);

        if ((major_number = GetDeviceMapperMajorNumber()) == -1)
        {
            Log::error("[%s,%d] Couldn't get device mapper major number", __FUNCTION__, __LINE__);
        }
        else
        {
            rv = dm_device_get_name(major_number,
                                    minor_number,
                                    0,
                                    dm_name,
                                    dm_name_sz);
        }
    }

    return rv;
}

void DmVerityMonitor::GUdevUeventCallback(GUdevClient* client,
                                          char* action,
                                          GUdevDevice* device,
                                          gpointer user_data)
{
    DmVerityMonitor* self = static_cast<DmVerityMonitor*>(user_data);
    const gchar* dm_verity_err_block_nr = g_udev_device_get_property(device, "DM_VERITY_ERR_BLOCK_NR");

    if (dm_verity_err_block_nr != NULL)
    {
        const gchar* devname = g_udev_device_get_property(device, "DEVNAME");

        if (devname == NULL)
        {
            Log::error("[%s,%d] DEVNAME: Unknown, DM_VERITY_ERR_BLOCK_NR: %s\n", __FUNCTION__, __LINE__, dm_verity_err_block_nr);
        }
        else
        {
            Log::error("[%s,%d] DEVNAME: %s, DM_VERITY_ERR_BLOCK_NR: %s\n", __FUNCTION__, __LINE__, devname, dm_verity_err_block_nr);

            if (self->m_callback != NULL)
            {
                char dm_name[PATH_MAX];

                if (GetDmName(devname, dm_name, sizeof dm_name) != 1)
                {
                    Log::error("[%s,%d] DEVNAME: %s Couldn't get DM name\n", __FUNCTION__, __LINE__, devname);
                }
                else
                {
                    self->m_callback(dm_name, self->m_user_data);
                }
            }
        }
    }
}

gboolean DmVerityMonitor::NotifyThreadStarted(gpointer user_data)
{
    DmVerityMonitor* self = static_cast<DmVerityMonitor*>(user_data);

    Log::info("[%s,%d] Monitor thread listening to uevents", __FUNCTION__, __LINE__);

    {
        std::unique_lock<std::mutex> lock(self->m_monitor_mtx);
        self->m_monitor_started = true;
    }

    self->m_monitor_cv.notify_one();
    return FALSE;
}

void DmVerityMonitor::MonitorThread()
{
    const gchar* const subsystems[] = { "block", NULL };
    GMainContext* context = g_main_context_new();
    g_main_context_push_thread_default(context);
    m_loop = g_main_loop_new(context, FALSE);
    GUdevClient* gudev_client = g_udev_client_new(subsystems);
    gulong handler_id = 0;

    if ((handler_id = g_signal_connect(gudev_client, "uevent", G_CALLBACK(GUdevUeventCallback), this)) == 0)
    {
        Log::error("[%s,%d] g_signal_connect failed", __FUNCTION__, __LINE__);
    }
    else
    {
        GSource* source = g_idle_source_new();
        g_source_set_callback(source, DmVerityMonitor::NotifyThreadStarted, this, NULL);

        if (g_source_attach(source, context) == 0)
        {
            Log::error("[%s,%d] g_source_attach failed", __FUNCTION__, __LINE__);
        }
        else
        {
            g_main_loop_run(m_loop);
            g_source_destroy(source);
        }

        g_source_unref(source);
        g_signal_handler_disconnect(gudev_client, handler_id);
    }

    g_object_unref(gudev_client);
    g_main_loop_unref(m_loop);
    g_main_context_pop_thread_default(context);
    g_main_context_unref(context);
    std::unique_lock<std::mutex> lock(m_monitor_mtx);
    m_monitor_started = false;
    m_monitor_cv.notify_one();
}

DmVerityMonitor::DmVerityMonitor(DmVerityMonitorCb callback, void* user_data):
    m_monitor_started(false),
    m_callback(callback),
    m_loop(NULL),
    m_user_data(user_data)
{
    std::chrono::seconds timeout{10};
    std::unique_lock<std::mutex> lock(m_monitor_mtx);
    m_monitor_thread = std::thread(std::bind(&DmVerityMonitor::MonitorThread, this));

    if (!m_monitor_cv.wait_for(lock, timeout, [this]{return m_monitor_started;}))
    {
        Log::error("[%s,%d] Monitor didn't start", __FUNCTION__, __LINE__);
        throw std::runtime_error("Monitor didn't start");
    }

    Log::info("[%s,%d] Monitor started", __FUNCTION__, __LINE__);
}

DmVerityMonitor::~DmVerityMonitor()
{
    g_main_loop_quit(m_loop);
    m_monitor_thread.join();
    Log::info("[%s,%d] Monitor stopped", __FUNCTION__, __LINE__);
}
} // namespace mntfsimg

