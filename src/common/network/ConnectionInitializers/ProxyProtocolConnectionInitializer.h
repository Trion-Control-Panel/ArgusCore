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

#ifndef ARGUSCORE_PROXY_PROTOCOL_CONNECTION_INITIALIZER_H
#define ARGUSCORE_PROXY_PROTOCOL_CONNECTION_INITIALIZER_H

#include "IpAddress.h"
#include "Log.h"
#include "ProxyProtocol.h"
#include "SocketConnectionInitializer.h"
#include <boost/asio/buffer.hpp>
#include <boost/asio/read.hpp>
#include <boost/system/error_code.hpp>
#include <vector>

namespace Trinity::Net
{
namespace ProxyProtocol
{
// The header is sent in clear before anything else, so on a TLS socket it has to be read below the TLS layer.
template <typename Stream>
decltype(auto) GetTransportLayer(Stream& stream)
{
    if constexpr (requires { stream.next_layer(); })
        return (stream.next_layer());
    else
        return (stream);
}
}

/**
    Reads the PROXY protocol header a TCP proxy sends at the start of a forwarded connection and replaces the remote
    address of the socket (the proxy) with the address of the real client found in it.

    Must be the first initializer of the chain: every later step (ip ban check, TLS handshake, protocol handshake)
    then sees the real client address and an untouched stream. A connection without a valid header is closed.
*/
template <typename SocketImpl>
struct ProxyProtocolConnectionInitializer final : SocketConnectionInitializer
{
    explicit ProxyProtocolConnectionInitializer(SocketImpl* socket) : _socket(socket) { }

    void Start() override
    {
        ProxyProtocol::ParseResult result = ProxyProtocol::Parse(_header);
        switch (result.Status)
        {
            case ProxyProtocol::ParseStatus::Incomplete:
            {
                // read exactly what the parser asks for, never more: what follows the header is not ours
                std::size_t received = _header.size();
                _header.resize(received + result.BytesNeeded);
                boost::asio::async_read(ProxyProtocol::GetTransportLayer(_socket->underlying_stream()),
                    boost::asio::buffer(_header.data() + received, result.BytesNeeded),
                    [socketRef = _socket->weak_from_this(), self = this->shared_from_this()]
                    (boost::system::error_code const& error, std::size_t /*transferredBytes*/)
                    {
                        std::shared_ptr<SocketImpl> socket = static_pointer_cast<SocketImpl>(socketRef.lock());
                        if (!socket)
                            return;

                        if (error)
                        {
                            socket->CloseSocket();
                            return;
                        }

                        self->Start();
                    });
                break;
            }
            case ProxyProtocol::ParseStatus::Complete:
                if (result.SourceAddress)
                {
                    TC_LOG_TRACE("network", "ProxyProtocolConnectionInitializer: connection from proxy {} is client {}:{}",
                        _socket->GetRemoteIpAddress(), *result.SourceAddress, result.SourcePort);
                    _socket->SetRemoteEndpoint(*result.SourceAddress, result.SourcePort);
                }

                _header.clear();

                if (this->next)
                    this->next->Start();
                break;
            default:
                TC_LOG_WARN("network", "ProxyProtocolConnectionInitializer: {} did not send a valid PROXY protocol header, closing connection. "
                    "With Network.EnableProxyProtocol enabled only a proxy that sends this header may connect.", _socket->GetRemoteIpAddress());
                _socket->CloseSocket();
                break;
        }
    }

private:
    SocketImpl* _socket;
    std::vector<uint8> _header;
};
}

#endif // ARGUSCORE_PROXY_PROTOCOL_CONNECTION_INITIALIZER_H
