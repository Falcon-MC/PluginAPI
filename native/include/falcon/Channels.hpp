#pragma once

#include "falcon/Player.hpp"
#include "falcon/Translatable.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace falcon {
    /**
     * Named audiences, such as a faction or the staff: a message sent to a channel reaches the players that hold its
     * permission and the ones added to it. Player::setChatChannel makes a player chat in one.
     */
    class Channels {
    public:
        /**
         * An empty permission leaves only the players added; one nobody registered belongs to the operators. The prefix
         * goes before the names in the channel's chat. False for an empty name or one already taken.
         */
        bool add(const std::string &name, const std::string &permission, const std::string &prefix = "") const {
            return detail::offers(&FalconServerApi::registerChannel)
                   && detail::api().registerChannel(detail::plugin(), name.c_str(), permission.c_str(),
                                                    prefix.c_str()) != 0;
        }

        /** Only a channel of this plugin; the ones left go when it is disabled. */
        bool remove(const std::string &name) const {
            return detail::offers(&FalconServerApi::unregisterChannel)
                   && detail::api().unregisterChannel(detail::plugin(), name.c_str()) != 0;
        }

        /** The channels of every plugin. */
        std::vector<std::string> names() const {
            std::vector<std::string> names;
            if (!detail::offers(&FalconServerApi::channelName))
                return names;
            const uint32_t count = detail::api().channelCount();
            for (uint32_t index = 0; index < count; ++index)
                names.push_back(detail::text(detail::api().channelName(index)));
            return names;
        }

        /** Until the player leaves the server; false for an unknown channel. */
        bool addPlayer(const std::string &channel, const Player &player) const {
            return detail::offers(&FalconServerApi::channelAddPlayer)
                   && detail::api().channelAddPlayer(channel.c_str(), player.handle()) != 0;
        }

        /** Takes addPlayer back: the permission still opens the channel. */
        bool removePlayer(const std::string &channel, const Player &player) const {
            return detail::offers(&FalconServerApi::channelRemovePlayer)
                   && detail::api().channelRemovePlayer(channel.c_str(), player.handle()) != 0;
        }

        bool hasPlayer(const std::string &channel, const Player &player) const {
            return detail::offers(&FalconServerApi::channelHasPlayer)
                   && detail::api().channelHasPlayer(channel.c_str(), player.handle()) != 0;
        }

        /** How many players it reached, -1 for an unknown channel. */
        int32_t send(const std::string &channel, const std::string &message) const {
            if (!detail::offers(&FalconServerApi::channelSendMessage))
                return -1;
            return detail::api().channelSendMessage(channel.c_str(), message.c_str());
        }

        /** As send, each player in their language. */
        int32_t sendTranslated(const std::string &channel, const Translatable &message) const {
            if (!detail::offers(&FalconServerApi::channelSendTranslated))
                return -1;
            const std::vector<FalconMessagePart> parts = message.parts();
            return detail::api().channelSendTranslated(channel.c_str(), parts.data(), (uint32_t) parts.size());
        }
    };
}
