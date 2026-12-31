#pragma once

#include "falcon/Api.hpp"
#include "falcon/Entity.hpp"
#include "falcon/Events.hpp"
#include "falcon/Player.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace falcon {
    enum class MiddlewareStep : uint32_t {
        /** The account passed every check of the server and has no resource packs yet. */
        Login = FALCON_MIDDLEWARE_LOGIN,
        /** The world is sent and the client still shows its loading screen, before PlayerJoinEvent. */
        Spawn = FALCON_MIDDLEWARE_SPAWN,
        /** A packet the server read and has not handled yet. */
        Packet = FALCON_MIDDLEWARE_PACKET
    };

    /**
     * What waits, and the player it belongs to. Keep a copy to answer later: next, drop and disconnect can be called from
     * any thread, and only the first answer counts.
     */
    class MiddlewareContext {
    public:
        MiddlewareContext(uint64_t token, uint64_t playerId, MiddlewareStep step, uint32_t packetId, std::string data)
                : mToken(token), mPlayerId(playerId), mStep(step), mPacketId(packetId),
                  mData(std::make_shared<const std::string>(std::move(data))) {
        }

        MiddlewareStep step() const {
            return mStep;
        }

        /** 0 at Login and Spawn. */
        uint32_t packetId() const {
            return mPacketId;
        }

        /** The bytes after the header, empty at Login and Spawn. */
        const std::string &data() const {
            return *mData;
        }

        /** The runtime id, the same until the player leaves. */
        uint64_t playerId() const {
            return mPlayerId;
        }

        /** Empty once the player left; server thread only. */
        std::optional<Player> player() const {
            FalconEntity *entity = detail::api().serverEntity(mPlayerId);
            return entity == nullptr ? std::nullopt : Entity(entity).asPlayer();
        }

        void next() const {
            settle(FALCON_MIDDLEWARE_NEXT, std::nullopt);
        }

        /** Forgets the packet; disconnects the player at Login and Spawn. */
        void drop() const {
            settle(FALCON_MIDDLEWARE_DROP, std::nullopt);
        }

        void disconnect(std::string reason) const {
            settle(FALCON_MIDDLEWARE_DISCONNECT, std::move(reason));
        }

    private:
        struct Answer {
            uint64_t mToken;
            FalconMiddlewareResult mResult;
            std::optional<std::string> mReason;
        };

        void settle(FalconMiddlewareResult result, std::optional<std::string> reason) const {
            auto answer = std::make_unique<Answer>(Answer{mToken, result, std::move(reason)});
            if (std::this_thread::get_id() == detail::gServerThread)
                send(answer.release());
            else if (detail::api().scheduleTask(detail::plugin(), &send, answer.get(), 0, 0) != 0)
                answer.release();
        }

        static void send(void *userData) {
            const std::unique_ptr<Answer> answer(static_cast<Answer *>(userData));
            detail::api().middlewareSettle(detail::plugin(), answer->mToken, answer->mResult,
                                           answer->mReason ? answer->mReason->c_str() : nullptr);
        }

        uint64_t mToken;
        uint64_t mPlayerId;
        MiddlewareStep mStep;
        uint32_t mPacketId;
        std::shared_ptr<const std::string> mData;
    };

    struct Middleware {
        /** For the log. */
        std::string name;
        MiddlewareStep step = MiddlewareStep::Spawn;
        /** The packets to hold at MiddlewareStep::Packet. */
        std::vector<uint32_t> packets;
        EventPriority priority = EventPriority::Normal;
        /** A single time for each session, for packets. */
        bool once = false;
        /** Which players a packet is held for: those still loading the world, those in it. */
        bool whileLoading = false;
        bool whileSpawned = true;
        /**
         * Runs on the server thread. The player waits until the context is answered, here or later. An exception drops
         * the packet, and disconnects the player at Login and Spawn.
         */
        std::function<void(const MiddlewareContext &context)> handle;
    };

    /** Makes players wait while a plugin loads their data, without blocking the server. */
    class Middlewares {
    public:
        /** False on a server older than these functions. */
        static bool available() {
            return detail::offers(&FalconServerApi::middlewareSettle);
        }

        /** For every player. Returns its id, 0 when it is refused. */
        uint64_t add(Middleware middleware) const {
            return add(nullptr, std::move(middleware));
        }

        /** For this player, until they leave. */
        uint64_t add(const Player &player, Middleware middleware) const {
            return player.handle() == nullptr ? 0 : add(player.handle(), std::move(middleware));
        }

        /** What still waits for it is dropped. */
        bool remove(uint64_t middleware) const {
            return available() && detail::api().removeMiddleware(detail::plugin(), middleware) != 0;
        }

    private:
        using Handler = std::function<void(const MiddlewareContext &)>;

        static uint64_t add(FalconPlayer *player, Middleware middleware) {
            if (!available() || !middleware.handle)
                return 0;
            auto handler = std::make_unique<Handler>(std::move(middleware.handle));
            const uint32_t states = (middleware.whileLoading ? FALCON_MIDDLEWARE_WHILE_LOADING : 0u)
                                    | (middleware.whileSpawned ? FALCON_MIDDLEWARE_WHILE_SPAWNED : 0u);
            if (states == 0)
                return 0;
            const FalconMiddlewareDescriptor descriptor{middleware.name.c_str(),
                                                        static_cast<FalconMiddlewareStep>(middleware.step),
                                                        middleware.packets.data(),
                                                        static_cast<uint32_t>(middleware.packets.size()),
                                                        static_cast<FalconEventPriority>(middleware.priority),
                                                        middleware.once ? 1 : 0, states, &run, &release, handler.get()};
            const uint64_t id = player == nullptr
                                        ? detail::api().registerMiddleware(detail::plugin(), &descriptor)
                                        : detail::api().playerRegisterMiddleware(detail::plugin(), player, &descriptor);
            if (id != 0)
                handler.release();
            return id;
        }

        static void run(const FalconMiddlewareCall *call, void *userData) {
            bool answered = false;
            detail::guarded("A middleware threw an exception", [&] {
                std::string data;
                if (call->size != 0)
                    data.assign(reinterpret_cast<const char *>(call->data), call->size);
                const uint64_t playerId = detail::api().entityRuntimeId(detail::api().playerEntity(call->player));
                (*static_cast<Handler *>(userData))(MiddlewareContext(
                        call->token, playerId, static_cast<MiddlewareStep>(call->step), call->packetId, std::move(data)));
                answered = true;
            });
            if (!answered)
                detail::api().middlewareSettle(detail::plugin(), call->token, FALCON_MIDDLEWARE_DROP, nullptr);
        }

        static void release(void *userData) {
            delete static_cast<Handler *>(userData);
        }
    };
}
