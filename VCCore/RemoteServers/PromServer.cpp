// -----------------------------------------------------------------------------
// This file is part of VirtualC64
//
// Copyright (C) Dirk W. Hoffmann. www.dirkwhoffmann.de
// This FILE is dual-licensed. You are free to choose between:
//
//     - The GNU General Public License v3 (or any later version)
//     - The Mozilla Public License v2
//
// SPDX-License-Identifier: GPL-3.0-or-later OR MPL-2.0
// -----------------------------------------------------------------------------

#include "vcconfig.h"
#include "PromServer.h"
#include "Emulator.h"
#include "httplib.h"
#include <thread>

namespace vc64 {

void
PromServer::_initialize()
{
    config.transport = TransportProtocol::HTTP;
}

void
PromServer::_dump(Category category, std::ostream &os) const
{
    RemoteServer::_dump(category, os);
}

Transport &
PromServer::transport()
{
    switch (config.transport) {

        case TransportProtocol::HTTP: return http;

        default:
            fatalError;
    }
}

const Transport &
PromServer::transport() const
{
    return const_cast<PromServer *>(this)->transport();
}

bool
PromServer::isSupported(TransportProtocol protocol) const
{
    return protocol == TransportProtocol::HTTP;
}

void
PromServer::didReceive(const httplib::Request &req, httplib::Response &res)
{
    res.set_content(respond(req), "text/plain");
}

string
PromServer::respond(const httplib::Request& request)
{
    std::ostringstream output;

    auto translate = [&](const string& metric,
                         const string& help,
                         const string& type,
                         auto value,
                         const std::map<string, string>& labels = {}) {

        if (!help.empty()) {
            output << "# HELP " << metric << " " << help << "\n";
        }
        if (!metric.empty()) {
            output << "# TYPE " << metric << " " << type << "\n";
        }
        output << metric;
        if (!labels.empty()) {
            output << "{";
            bool first = true;
            for (const auto& [key,val] : labels) {
                if (!first) output << ",";
                output << key << "=\"" << val << "\"";
                first = false;
            }
            output << "}";
        }
        output << " " << value << "\n\n";
    };

    output << std::fixed << std::setprecision(4);

    {   auto stats = emulator.metrics.current();

        translate("vc64_cpu_load", "",
                  "gauge", std::to_string(stats.cpuLoad),
                  {{"component","emulator"}});

        translate("vc64_fps", "",
                  "gauge", std::to_string(stats.fps),
                  {{"component","emulator"}});

        translate("vc64_cpu_mhz", "",
                  "gauge", std::to_string(stats.mhz),
                  {{"component","emulator"}});

        translate("vc64_resyncs", "",
                  "gauge", std::to_string(stats.resyncs),
                  {{"component","emulator"}});
    }

    {   auto stats_1 = cia1.metrics.current();
        auto stats_2 = cia2.metrics.current();

        translate("vc64_ciaa_idle_sec", "",
                  "gauge", std::to_string(stats_1.idleCycles),
                  {{"component","cia1"}});
        translate("vc64_ciab_idle_sec", "",
                  "gauge", std::to_string(stats_2.idleCycles),
                  {{"component","cia2"}});

        translate("vc64_cia_idle_sec_total", "",
                  "gauge", std::to_string(stats_1.totalCycles),
                  {{"component","cia1"}});
        translate("vc64_cia_idle_sec_total", "",
                  "gauge", std::to_string(stats_2.totalCycles),
                  {{"component","cia2"}});

        translate("vc64_cia_idle_percentage", "",
                  "gauge", std::to_string(stats_1.idlePercentage),
                  {{"component","cia1"}});
        translate("vc64_cia_idle_percentage", "",
                  "gauge", std::to_string(stats_2.idlePercentage),
                  {{"component","cia2"}});
    }

    {   auto stats = audioPort.metrics.current();

        translate("vc64_audio_buffer_exceptions", "",
                  "gauge", std::to_string(stats.bufferOverflows),
                  {{"component","audio"},{"type","overflow"}});
        translate("vc64_audio_buffer_exceptions", "",
                  "gauge", std::to_string(stats.bufferUnderflows),
                  {{"component","audio"},{"type","underflow"}});

        translate("vc64_audio_samples", "",
                  "gauge", std::to_string(stats.consumedSamples),
                  {{"component","audio"},{"type","consumed"}});
        translate("vc64_audio_samples", "",
                  "gauge", std::to_string(stats.producedSamples),
                  {{"component","audio"},{"type","produced"}});
        translate("vc64_audio_samples", "",
                  "gauge", std::to_string(stats.idleSamples),
                  {{"component","audio"},{"type","idle"}});

        translate("vc64_audio_fill_level", "",
                  "gauge", std::to_string(stats.fillLevel),
                  {{"component","audio"}});
    }

    return output.str();
}

/*
void
PromServer::switchState(SrvState newState)
{
    http.switchState(newState);

    // Inform the GUI
    msgQueue.put(Msg::SRV_STATE, (i64)newState);
}

void
PromServer::main()
{
    http.main(config.port, "/metrics");
}

void
PromServer::main()
{
    try {

        // Create the HTTP server
        if (!srv) srv = new httplib::Server();

        // Define the "/metrics" endpoint where Prometheus will scrape metrics
        srv->Get("/metrics", [this](const httplib::Request& req, httplib::Response& res) {

            switchState(SrvState::CONNECTED);
            res.set_content(respond(req), "text/plain");
        });

        // Start the server to listen on localhost
        logmsg(LOG_SRV, "Starting Prometheus data provider\n");
        srv->listen("localhost", (int)config.port);

    } catch (std::exception &err) {

        logmsg(LOG_SRV, "Server thread interrupted\n");
        handleError(err.what());
    }
}
*/

}
