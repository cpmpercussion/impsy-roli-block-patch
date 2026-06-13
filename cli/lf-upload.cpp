#include "lf-upload.h"

using namespace juce;
using namespace roli;   // Block, Program, PhysicalTopologySource, BlockTopology

namespace
{
    // A Block::Program whose Littlefoot source is just a string we hand it.
    // setProgram() invokes the Littlefoot compiler internally and uploads the
    // resulting bytecode to the Block.
    struct LittlefootProgram : public Block::Program
    {
        LittlefootProgram (Block& b, String c) : Block::Program (b), code (std::move (c)) {}
        String getLittleFootProgram() override   { return code; }
        Array<File> getSearchPaths() override     { return {}; }
        String code;
    };

    // One global declaration for a single <variable> element.
    String declForVariable (const XmlElement& v)
    {
        auto name = v.getStringAttribute ("name");
        if (name.isEmpty())
            return {};

        auto type  = v.getStringAttribute ("type", "int");
        auto value = v.getStringAttribute ("value");

        if (type == "bool")
        {
            bool b = value.equalsIgnoreCase ("true") || value == "1";
            return "bool " + name + " = " + (b ? "true" : "false") + ";";
        }

        if (type == "float")
            return "float " + name + " = " + (value.isEmpty() ? "0" : value) + ";";

        if (type == "option")
        {
            // Dashboard stores an option as the 0-based index of the selected
            // value within the ';'-separated options list.
            auto choices = StringArray::fromTokens (v.getStringAttribute ("options"), ";", "");
            choices.removeEmptyStrings();
            int idx = jmax (0, choices.indexOf (value));
            return "int " + name + " = " + String (idx) + ";";
        }

        // "int" and "colour" are both plain 32-bit ints in Littlefoot. A colour
        // such as 0xFF201528 overflows a signed int, but the compiler keeps the
        // low 32 bits, so the ARGB value is preserved.
        return "int " + name + " = " + (value.isEmpty() ? "0" : value) + ";";
    }
}

String injectMetadataGlobals (const String& source)
{
    const String closeTag ("</metadata>");
    auto start = source.indexOf ("<metadata");
    auto end   = source.indexOf (closeTag);
    if (start < 0 || end < 0)
        return source;                                   // no metadata, nothing to do

    auto block = source.substring (start, end + closeTag.length());

    XmlDocument doc (block);
    std::unique_ptr<XmlElement> xml (doc.getDocumentElement());
    if (xml == nullptr)
    {
        Logger::writeToLog ("warning: could not parse <metadata> block ("
                            + doc.getLastParseError() + "); uploading source unchanged.");
        return source;
    }

    StringArray decls;
    std::function<void (const XmlElement&)> walk = [&] (const XmlElement& e)
    {
        if (e.hasTagName ("variable"))
        {
            auto d = declForVariable (e);
            if (d.isNotEmpty())
                decls.add (d);
        }
        for (auto* child = e.getFirstChildElement(); child != nullptr; child = child->getNextElement())
            walk (*child);
    };
    walk (*xml);

    if (decls.isEmpty())
        return source;

    return "// --- globals injected from <metadata> by lf-upload ---\n"
         + decls.joinIntoString ("\n") + "\n\n"
         + source;
}

Uploader::Uploader (UploadOptions options) : opts (std::move (options))
{
    pts.addListener (this);
}

Uploader::~Uploader()
{
    pts.removeListener (this);
}

void Uploader::topologyChanged()
{
    if (finished)
        return;

    auto topology = pts.getCurrentTopology();
    if (topology.blocks.isEmpty())
        return;                                  // keep waiting for a device

    blockSeen = true;

    if (opts.blockIndex < 0 || opts.blockIndex >= topology.blocks.size())
    {
        message  = "Block index " + String (opts.blockIndex) + " out of range ("
                 + String (topology.blocks.size()) + " block(s) connected).";
        finished = true;
        return;
    }

    perform (topology.blocks[opts.blockIndex]);
    finished = true;
}

void Uploader::perform (Block::Ptr block)
{
    auto label = block->getDeviceDescription() + " (serial " + block->serialNumber + ")";

    if (opts.factoryReset)
    {
        block->factoryReset();
        success = true;
        message = "Factory reset " + label + ".";
        return;
    }

    File file = File::isAbsolutePath (opts.filePath)
                  ? File (opts.filePath)
                  : File::getCurrentWorkingDirectory().getChildFile (opts.filePath);

    if (! file.existsAsFile())
    {
        message = "File not found: " + file.getFullPathName();
        return;
    }

    auto raw    = file.loadFileAsString();
    auto source = opts.injectMetadataVars ? injectMetadataGlobals (raw) : raw;

    Result r = block->setProgram (std::make_unique<LittlefootProgram> (*block, source));
    if (r.failed())
    {
        message = "Upload failed: " + r.getErrorMessage();
        return;
    }

    if (opts.save)
        block->saveProgramAsDefault();

    success = true;
    message = "Uploaded " + file.getFileName() + " to " + label
            + (opts.save ? " and saved as default." : ".");
}
