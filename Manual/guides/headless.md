# Headless App {#guide_headless}


The headless app is a small command-line program that performs smoke tests at the end of an automated build chain. It creates an emulator instance, launches the emulator thread, and runs RetroShell scripts through the scripting interface. The program is a good starting point to learn how to embed the emulator core into your project: it shows how to launch the emulator, how to configure it, how to hand it work, and how to process messages in a registered callback.

The interesting part is the function that runs a script. It does the following:

1. Creates the emulator and launches the emulator thread, registering `vc64::process` as message callback.
2. Installs the MEGA65 OpenROMs, so that no original ROMs are needed, and disconnects the floppy drives.
3. Starts the script with [execScriptAsync()](@ref vc64::RetroShellAPI::execScriptAsync), which returns immediately with the job identifier of the script.
4. Waits until the callback reports that this job has finished.

The callback runs on the emulator thread. It only records the outcome of each finished job (`RSH_ERROR` or `RSH_DONE`, with the job identifier in `value2`) and wakes up the waiting main thread. The outcome is recorded rather than compared with the identifier right away, because the message may arrive before `execScriptAsync()` has returned.

```cpp
void
Headless::runScript(const fs::path &path)
{
    // Read the input script
    // Script script(path);

    // Create an emulator instance
    VirtualC64 c64;

    // Launch the emulator thread
    c64.launch(this, vc64::process);

    // Plug in the three MEGA65 OpenROMs
    c64.c64.installOpenRoms();
    c64.c64.deleteRom(RomType::C64_VC1541);
    c64.setAsync(Opt::DRV_CONNECT, false, 0);
    c64.setAsync(Opt::DRV_CONNECT, false, 1);

    // Redirect shell output to the console in verbose mode
    if (keys.find("verbose") != keys.end()) c64.retroShell.setStream(std::cout);

    // Execute script
    auto job = c64.retroShell.execScriptAsync(path);

    // Wait until the script has finished
    const auto deadline = utl::Time::now() + utl::Time::seconds(500.0);
    while (true) {

        {   std::lock_guard<std::mutex> lock(jobLock);

            if (aborted) break;

            if (auto it = finishedJobs.find(job); it != finishedJobs.end()) {

                if (it->second) returnCode = 1;
                break;
            }
        }

        if (utl::Time::now() >= deadline) {

            std::cout << "Timeout: The script has not finished" << std::endl;
            returnCode = 1;
            break;
        }
        waitForWakeUp(utl::Time::seconds(1.0));
    }
}
```

The message callback consists of a plain function that forwards to a member function of the application object, which was passed as the `listener` argument to [launch()](@ref vc64::VirtualC64::launch):

```cpp
void
process(const void *listener, Message msg, std::exception_ptr)
{
    ((Headless *)listener)->process(msg);
}

void
Headless::process(Message msg)
{
    static bool messages = keys.find("messages") != keys.end();
    
    if (messages) {
        
        std::cout << MsgEnum::key(msg.type);
        std::cout << "(" << msg.value << ")";
        std::cout << std::endl;
    }

    switch (msg.type) {

        case Msg::RSH_ERROR:
        case Msg::RSH_DONE:

            // The script runs in the main shell (id 0). value2 is the job.
            if (msg.value == 0) {

                {   std::lock_guard<std::mutex> lock(jobLock);
                    finishedJobs[isize(msg.value2)] = msg.type == Msg::RSH_ERROR;
                }
                wakeUp();
            }
            break;

        case Msg::ABORT:

            {   std::lock_guard<std::mutex> lock(jobLock);
                aborted = true;
            }
            wakeUp();
            break;

        default:
            break;
    }
}
```
