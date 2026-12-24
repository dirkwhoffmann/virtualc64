// -----------------------------------------------------------------------------
// This file is part of corelib - The emulator core framework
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

#include "CoreObject.h"
#include "coredebug.h"
#include "utl/abilities/LogMacros.h"
#include "utl/abilities/Synchronizable.h"
#include <deque>
#include <exception>

namespace corelib {

/* Message queue
 *
 * Message is the emulator's message type. It has to provide the elements type,
 * value, value2, and str. MsgEnum translates message types into strings.
 */
template <class Message, class MsgEnum>
class MessageQueue : CoreObject, utl::Synchronizable {

public:

    // Message identifier
    using Msg = decltype(Message::type);

    // Signature of the listener's callback function
    using Callback = void(const void *, Message, std::exception_ptr);

private:

    /* Maximum number of pending messages. Messages only pile up while no
     * listener is registered (before a client attaches, or if the client
     * polls with get()). A message that arrives at a full queue is dropped.
     */
    static constexpr isize CAPACITY = 65536;

    // A pending message, together with its attached string and the exception it reports (if any)
    struct Entry {

        Message message;
        string str;
        std::exception_ptr exception;
    };

    // All pending messages
    std::deque<Entry> entries;

    // The attached string of the message that has been read last
    string current;

    // The registered listener
    const void *listener = nullptr;

    // The registered callback function
    Callback *callback = nullptr;

    // If disabled, no messages will be stored
    bool enabled = true;

    //
    // Constructing
    //

    //
    // Methods from CoreObject
    //

public:

    const char *objectName() const override { return "MsgQueue"; }


    //
    // Managing the queue
    //

public:

    void lock() { mutex.lock(); }
    void unlock() { mutex.unlock(); }

    // Registers a listener together with it's callback function
    void setListener(const void *listener, Callback *func);

    // Disables the message queue
    void disable() { enabled = false; }

    // Reads a message, together with the exception it reports (if any)
    bool get(Message &msg, std::exception_ptr &exception);

    // Sends a message
    void put(const Message &msg, const string &str = "", std::exception_ptr exception = nullptr);
    void put(Msg type, i64 payload = 0, i64 payload2 = 0, const string &str = "",
             std::exception_ptr exception = nullptr);
    void put(Msg type, const string &payload);

    // Sends a message that reports a failure
    void put(Msg type, std::exception_ptr exception);

    /* Sends a message with a structured payload. The emulator declares
     * the payload types by providing a setPayload() function for each of them.
     */
    template <typename T> requires requires (Message &msg, const T &payload) { setPayload(msg, payload); }
    void put(Msg type, const T &payload, const string &str = "", std::exception_ptr exception = nullptr)
    {
        Message msg { .type = type };
        setPayload(msg, payload);
        put(msg, str, exception);
    }
};


//
// Implementation
//

template <class Message, class MsgEnum> void
MessageQueue<Message, MsgEnum>::setListener(const void *listener, Callback *callback)
{
    {   SYNCHRONIZED

        this->listener = listener;
        this->callback = callback;

        /* Send all pending messages.
         *
         * Only when there is somewhere to send them: passing no callback is
         * how a client detaches, and draining into it would call through a
         * null pointer. The backlog is left in the queue for whoever
         * attaches next.
         */
        if (callback) {

            while (!entries.empty()) {

                Entry &entry = entries.front();

                Message m = entry.message;
                m.str = entry.str.c_str();
                callback(listener, m, entry.exception);

                entries.pop_front();
            }
        }
    }
}

template <class Message, class MsgEnum> bool
MessageQueue<Message, MsgEnum>::get(Message &msg, std::exception_ptr &exception)
{
    if (!enabled) return false;

    {   SYNCHRONIZED

        if (entries.empty()) return false;

        Entry &entry = entries.front();

        // Keep the attached string alive until the next call
        current = std::move(entry.str);
        msg = entry.message;
        msg.str = current.c_str();
        exception = entry.exception;

        entries.pop_front();
        return true;
    }
}

template <class Message, class MsgEnum> void
MessageQueue<Message, MsgEnum>::put(const Message &msg, const string &str, std::exception_ptr exception)
{
    if (enabled) {

        SYNCHRONIZED

        logmsg(LOG_MSG, "%s [%llx]\n", MsgEnum::key(msg.type), msg.value);

        if (listener) {

            // Send the message immediately if a listener has been registered
            Message m = msg;
            m.str = str.c_str();
            callback(listener, m, exception);

        } else if (isize(entries.size()) < CAPACITY) {

            entries.push_back(Entry { msg, str, exception });

        } else {

            logmsg(LOG_WARN, "Message lost: %s [%llx]\n", MsgEnum::key(msg.type), msg.value);
        }
    }
}

template <class Message, class MsgEnum> void
MessageQueue<Message, MsgEnum>::put(Msg type, i64 payload, i64 payload2, const string &str, std::exception_ptr exception)
{
    put( Message { .type = type, .value = payload, .value2 = payload2 }, str, exception);
}

template <class Message, class MsgEnum> void
MessageQueue<Message, MsgEnum>::put(Msg type, const string &payload)
{
    put( Message { .type = type }, payload);
}

template <class Message, class MsgEnum> void
MessageQueue<Message, MsgEnum>::put(Msg type, std::exception_ptr exception)
{
    put( Message { .type = type }, "", exception );
}

}
