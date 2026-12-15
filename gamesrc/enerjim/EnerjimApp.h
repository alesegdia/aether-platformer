#include <aether/aether.h>

namespace enerjim {

class EnerjimApp : public aether::core::Application
{
public:
    EnerjimApp(int w, int h);

    std::vector<std::string> GetAssetPaths() const override
    {
        return { "media/", "assets/" };
    }

protected:
    int Ready(const aether::core::CommandLineArguments& args) override;

    void Update(uint64_t delta) override;

    void Dispose() override;

    int level = 1;
};



}

