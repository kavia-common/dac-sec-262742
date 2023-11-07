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

#ifndef MNTFSIMG_MONITOR_HPP_
#define MNTFSIMG_MONITOR_HPP_

#include <condition_variable>
#include <mutex>
#include <thread>
#include <gudev/gudev.h>

namespace mntfsimg
{
using DmVerityMonitorCb = void (*)(const gchar* devname, void* user_data);

class DmVerityMonitor
{
public:
    DmVerityMonitor(DmVerityMonitorCb callback = NULL, void* user_data = NULL);
    ~DmVerityMonitor();
    DmVerityMonitor(const DmVerityMonitor&) = delete;
    DmVerityMonitor& operator=(DmVerityMonitor const&) = delete;
private:
    static void GUdevUeventCallback(GUdevClient* client,
                                    gchar* action,
                                    GUdevDevice* device,
                                    gpointer user_data);
    static gboolean NotifyThreadStarted(gpointer user_data);
    void MonitorThread();

    bool m_monitor_started;
    DmVerityMonitorCb m_callback;
    GMainLoop* m_loop;
    void* m_user_data;
    std::mutex m_monitor_mtx;
    std::condition_variable m_monitor_cv;
    std::thread m_monitor_thread;
};
} // namespace mntfsimg

#endif // #ifndef MNTFSIMG_MONITOR_HPP_

