#pragma once
namespace Gambit {
class GraphicsDevice {
public:
    virtual ~GraphicsDevice() = default;
    virtual bool initialize(int width, int height) = 0;
    virtual void beginFrame() = 0;
    virtual void endFrame() = 0;
    virtual void shutdown() = 0;
};
}
