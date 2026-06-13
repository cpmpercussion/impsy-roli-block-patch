/*
  lf-upload — headless Littlefoot uploader for ROLI BLOCKS.

  Compiles a .littlefoot file and uploads it to a connected Block using the
  open-source BLOCKS SDK (the same machinery ROLI Dashboard uses), so you can
  load a patch without Dashboard installed. With --save the program is burned to
  the Block's flash and persists with no host attached.
*/

#pragma once

#include <BlocksHeader.h>

struct UploadOptions
{
    juce::String filePath;          // path to the .littlefoot file
    int  blockIndex          = 0;   // which block in the topology (0 = master)
    bool save                = false;   // saveProgramAsDefault() after upload
    bool factoryReset        = false;   // ignore filePath; factory-reset instead
    bool injectMetadataVars  = true;    // synthesise globals from <metadata><variables>
};

// Replicates ROLI Dashboard's handling of the `/* <metadata><variables> */`
// block: turns each <variable> into a global declaration and prepends them, so
// scripts that reference metadata variables (e.g. our quad-pad patch) compile
// headlessly. Exposed for unit testing. Returns the source unchanged if there
// is no parseable metadata block.
juce::String injectMetadataGlobals (const juce::String& source);

// Watches the BLOCKS topology and, once the requested block appears, uploads
// (or factory-resets) it. Drive it by pumping the JUCE message loop until
// isFinished() returns true (see main.mm).
class Uploader : private roli::TopologySource::Listener
{
public:
    explicit Uploader (UploadOptions options);
    ~Uploader() override;

    bool         isFinished()    const noexcept { return finished; }
    bool         sawBlock()      const noexcept { return blockSeen; }
    bool         succeeded()     const noexcept { return success; }
    juce::String statusMessage() const          { return message; }

private:
    void topologyChanged() override;
    void perform (roli::Block::Ptr block);

    UploadOptions opts;
    roli::PhysicalTopologySource pts;
    bool finished  = false;
    bool blockSeen = false;
    bool success   = false;
    juce::String message;
};
