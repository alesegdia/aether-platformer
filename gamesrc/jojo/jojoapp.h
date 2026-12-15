#include <aether/aether.h>

namespace jojo {

class JojoApp : public aether::core::Application
{
public:
    JojoApp(int w, int h);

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

