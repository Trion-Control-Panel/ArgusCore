/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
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

#include "TokenPackets.h"
#include "Log.h"
#include "Player.h"
#include "WorldSession.h"

void WorldSession::HandleCommerceTokenGetLog(WorldPackets::Token::CommerceTokenGetLog& commerceTokenGetLog)
{
    WorldPackets::Token::CommerceTokenGetLogResponse response;

    /// @todo: 6.x fix implementation
    response.ClientToken = commerceTokenGetLog.ClientToken;
    response.Result = TOKEN_RESULT_SUCCESS;

    SendPacket(response.Write());
}

void WorldSession::HandleCommerceTokenGetMarketPrice(WorldPackets::Token::CommerceTokenGetMarketPrice& commerceTokenGetMarketPrice)
{
    WorldPackets::Token::CommerceTokenGetMarketPriceResponse response;

    /// @todo: 6.x fix implementation
    response.PriceGuarantee = 300000000;
    response.ClientToken = commerceTokenGetMarketPrice.ClientToken;
    response.ServerToken = TOKEN_RESULT_SUCCESS;
    //packet.ReadUInt32("UnkInt32");

    SendPacket(response.Write());
}

// There is no token auction here to buy from (the market price query above is a fixed placeholder and no
// token is ever listed), so the request is consumed without spending gold or granting anything.
void WorldSession::HandleConsumableTokenBuy(WorldPackets::Token::ConsumableTokenBuy& consumableTokenBuy)
{
    if (consumableTokenBuy.BuyerGuid != _player->GetGUID())
    {
        TC_LOG_ERROR("network", "CMSG_CONSUMABLE_TOKEN_BUY: {} sent a buy request for {}",
            _player->GetGUID().ToString(), consumableTokenBuy.BuyerGuid.ToString());
        return;
    }

    TC_LOG_DEBUG("network", "CMSG_CONSUMABLE_TOKEN_BUY: {} tried to buy a token at price {}, ignored - no token is for sale",
        _player->GetGUID().ToString(), consumableTokenBuy.CurrentMarketPrice);
}
