#include <drogon/drogon.h>
#include "JwtMiddleware.h"

using namespace drogon;

int main()
{
    drogon::app().loadConfigFile("../config.json");
    LOG_INFO << "Drogon JWT Auth Server starting...";
    drogon::app().registerMiddleware(std::make_shared<JwtMiddleware>());
    drogon::app().run();
    return 0;
}
