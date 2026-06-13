/*
  Entry point for lf-upload (macOS console app).

  Usage:
    lf-upload <file.littlefoot> [--save] [--block N] [--no-metadata-vars]
    lf-upload --reset [--block N]

  Pumps the JUCE message loop while PhysicalTopologySource discovers the Block,
  performs the upload, then lets the async transfer flush before exiting.
*/

#include "lf-upload.h"

using namespace juce;

namespace
{
    void printUsage()
    {
        std::fprintf (stderr,
            "Usage:\n"
            "  lf-upload <file.littlefoot> [--save] [--block N] [--no-metadata-vars]\n"
            "  lf-upload --reset [--block N]\n\n"
            "  --save               burn the program to the Block's flash (persists with no host)\n"
            "  --block N            target block index in the topology (default 0 = master)\n"
            "  --no-metadata-vars   do not synthesise globals from the <metadata> block\n"
            "  --reset              factory-reset the Block instead of uploading\n");
    }
}

int main (int argc, char* argv[])
{
    UploadOptions opts;

    for (int i = 1; i < argc; ++i)
    {
        String arg (argv[i]);

        if      (arg == "--save")              opts.save = true;
        else if (arg == "--reset")             opts.factoryReset = true;
        else if (arg == "--no-metadata-vars")  opts.injectMetadataVars = false;
        else if (arg == "--block")             opts.blockIndex = (i + 1 < argc) ? String (argv[++i]).getIntValue() : 0;
        else if (arg.startsWith ("-"))         { printUsage(); return 64; }
        else                                   opts.filePath = arg;
    }

    if (! opts.factoryReset && opts.filePath.isEmpty())
    {
        printUsage();
        return 64;
    }

    // Initialises the JUCE platform + message loop for a console app.
    ScopedJuceInitialiser_GUI juceInit;

    Uploader uploader (opts);
    auto* mm = MessageManager::getInstance();

    // Phase 1: wait for the target block to enumerate.
    const int discoveryTimeoutMs = 20000;
    int elapsed = 0;
    while (! uploader.isFinished() && elapsed < discoveryTimeoutMs)
    {
        mm->runDispatchLoopUntil (100);
        elapsed += 100;
    }

    if (! uploader.sawBlock())
    {
        std::fprintf (stderr, "No BLOCKS device found within %d s. Is it connected and powered?\n",
                      discoveryTimeoutMs / 1000);
        return 2;
    }

    // Phase 2: setProgram() compiles synchronously but the bytecode transfer is
    // async over the message loop — pump a little longer so it flushes.
    mm->runDispatchLoopUntil (3000);

    std::fprintf (uploader.succeeded() ? stdout : stderr,
                  "%s\n", uploader.statusMessage().toRawUTF8());
    return uploader.succeeded() ? 0 : 1;
}
