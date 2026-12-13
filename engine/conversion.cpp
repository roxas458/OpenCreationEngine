// SPDX-License-Identifier: GPL-3.0-or-later
#include "oce/runtime.hpp"
#include "oce/process.hpp"
#include <vector>
#include <stdexcept>
#include <string>
namespace oce {
namespace fs=std::filesystem;
void convert_skyrim(const fs::path& executable,const fs::path& data,const fs::path& session,const fs::path& plugins){
    const auto converter=fs::canonical(executable),input=fs::canonical(data);
    if(!fs::is_regular_file(converter)||!fs::is_directory(input)||!fs::is_regular_file(input/"Skyrim.esm"))
        throw std::invalid_argument("Expected converter executable and Skyrim Data directory");
    const auto output=fs::weakly_canonical(fs::absolute(session));
    auto i=input.begin(),o=output.begin();
    while(i!=input.end()&&o!=output.end()&&*i==*o){++i;++o;}
    if(i==input.end()||o==output.end())throw std::invalid_argument("Session must be separate from game Data");
    if(!fs::create_directory(output))throw std::invalid_argument("Use a new session directory with an existing parent");
    const auto pack=output/"pack";
    std::vector<std::string> args{process_path(converter),process_path(input),process_path(pack),"--record-reader","inhouse","--fail-fast","--report-json",process_path(output/"conversion.json")};
    if(!plugins.empty()){
        auto selected=fs::canonical(plugins);
        if(!fs::is_regular_file(selected))throw std::invalid_argument("Invalid plugin list");
        args.push_back("--plugins-file");args.push_back(process_path(selected));
    }
    run_process(args);
    run_process({process_path(converter),"check",process_path(pack),"--full"});
    Resources checked(pack);
    // Require the upstream conversion report as well as a successful integrity check.
    if(!fs::is_regular_file(output/"conversion.json"))throw std::runtime_error("Conversion report missing");
}
}
