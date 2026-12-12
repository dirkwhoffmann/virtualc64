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

#pragma once

#include "RemoteServer.h"
#include "Console.h"
#include "StdioTransport.h"
#include "TcpTransport.h"
#include "HttpTransport.h"
#include "json_fwd.h"

namespace vc64 {

namespace RPC {

const long PARSE_ERROR      = -32700; // Invalid JSON was received by the server
const long INVALID_REQUEST  = -32600; // The JSON sent is not a valid Request object
const long METHOD_NOT_FOUND = -32601; // The method does not exist / is not available
const long INVALID_PARAMS   = -32602; // Invalid method parameter(s)
const long INTERNAL_ERROR   = -32603; // Internal JSON-RPC error
const long SERVER_ERROR     = -32000; // Reserved for implementation-defined server-errors

}

class RpcServer final : public RemoteServer, public ConsoleDelegate {

    StdioTransport stdio = StdioTransport(*this);
    TcpTransport tcp = TcpTransport(*this);
    HttpTransport http = HttpTransport(*this);

public:

    using RemoteServer::RemoteServer;

    RpcServer& operator= (const RpcServer& other) {

        RemoteServer::operator=(other);
        return *this;
    }


    //
    // Methods from CoreObject
    //

protected:

    void _initialize() override;
    void _dump(Category category, std::ostream &os) const override;


    //
    // Methods from RemoteServer
    //

    Transport &transport() override;
    const Transport &transport() const override;
    bool isSupported(TransportProtocol protocol) const override;
    bool canRun() override { return true; }
    string endpoint() const override { return "/rpc"; }

public:

    void send(const string &payload) override;


    //
    // Notifying the client
    //

    /* Besides answering requests, the server keeps its client informed with
     * JSON-RPC notifications (requests without an id). Silicium's Hub
     * launches the emulator with the server on the stdio transport and
     * tracks the machine with them. Notifications are dropped while no client
     * is connected. The current state is announced again on connection.
     */

public:

    // Reports the execution state ("vmState")
    void reportState();

    /* Reports that the linked RVM has been written ("persist", followed
     * by "rvmChanged"). 'kind' is "workspace" or "snapshot". For a
     * snapshot, 'uuid' names the snapshot that has been added.
     */
    void reportRVMChange(const string &kind, const string &uuid = "");

    /* Reports that the machine is stored in another RVM now ("rvmSwitched").
     * 'reason' is "load" or "saveAs". The path is absolute.
     */
    void reportRVMSwitch(const fs::path &path, const string &uuid, const string &reason);

private:

    void notify(const string &method, const nlohmann::json &params);

private:


    //
    // Methods from TransportDelegate
    //

    void didStart() override;
    void didConnect() override;
    void didReceive(const string &payload) override;
    void didReceive(const struct httplib::Request &req, struct httplib::Response &res) override;


    //
    // Methods from ConsoleDelegate
    //

    void willExecute(const InputLine &input) override { };
    void didExecute(const InputLine &input, std::stringstream &ss) override;
    void didExecute(const InputLine &input, std::stringstream &ss, std::exception &e) override;


    //
    // Handling requests
    //

private:

    // Processes a received command, returning the response if one is available immediately
    optional<string> process(const string &payload, bool blocking);

    /* Processes a notification of the client:
     *
     *   loadSnapshot <uuid>: Restores a snapshot of the linked RVM.
     *   rvmChanged:      Re-reads the manifest of the linked RVM.
     *
     * Returns false if the method is unknown to the core. Such notifications
     * are left to the GUI, which receives all traffic (Msg::SRV_RECEIVE).
     */
    bool processNotification(const string &method, const nlohmann::json &params);

    // Executes a RetroShell command asynchroneously (non blocking)
    optional<string> execNonBlocking(const string &command, isize id);

    // Executes a RetroShell command synchroneously (blocking)
    optional<string> execBlocking(const string &command, isize id);

    // Assembles a JSON-RPC response
    string makeResult(isize id, const string &output);
    string makeError(isize id, std::exception_ptr error);
};

}
