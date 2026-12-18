#ifndef ACCOUNTDATAINFO_HPP
#define ACCOUNTDATAINFO_HPP
#include "Tools/Types/ApiInfo.hpp"

namespace Core
{

struct AccountDataInfo
{
    bool testnet = true;
    Tools::Types::Api api = {};

    bool operator==(const AccountDataInfo&) const = default;
};

}

#endif // ACCOUNTDATAINFO_HPP
