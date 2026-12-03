/*
 * This file is part of the ArgusCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "tc_catch2.h"

#include "IpAddress.h"

TEST_CASE("UnmapV4Address: only IPv4-mapped IPv6 addresses are changed", "[IpAddress]")
{
    using Trinity::Net::UnmapV4Address;
    using Trinity::Net::make_address;

    boost::asio::ip::address mapped = UnmapV4Address(make_address("::ffff:203.0.113.7"));
    REQUIRE(mapped.is_v4());
    REQUIRE(mapped.to_string() == "203.0.113.7");

    REQUIRE(UnmapV4Address(make_address("203.0.113.7")).to_string() == "203.0.113.7");
    REQUIRE(UnmapV4Address(make_address("2001:db8::7")).to_string() == "2001:db8::7");
    REQUIRE(UnmapV4Address(make_address("::1")).to_string() == "::1");
    REQUIRE(UnmapV4Address(make_address("::")).to_string() == "::");
}
