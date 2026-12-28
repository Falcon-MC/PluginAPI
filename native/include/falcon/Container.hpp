#pragma once

#include "falcon/Player.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>

namespace falcon {
    enum class ContainerOpenResult : uint32_t {
        Opened = FALCON_CONTAINER_OPENED,
        PlayerNotReady = FALCON_CONTAINER_PLAYER_NOT_READY,
        PlayerDead = FALCON_CONTAINER_PLAYER_DEAD,
        PlayerSleeping = FALCON_CONTAINER_PLAYER_SLEEPING,
        PlayerSpectating = FALCON_CONTAINER_PLAYER_SPECTATING,
        PreviousScreenClosing = FALCON_CONTAINER_PREVIOUS_SCREEN_CLOSING,
        ScreenOpen = FALCON_CONTAINER_SCREEN_OPEN,
        Unsupported = FALCON_CONTAINER_UNSUPPORTED,
        Invalid = FALCON_CONTAINER_INVALID
    };

    enum class ContainerCloseReason : uint32_t {
        PlayerClosed = FALCON_CONTAINER_CLOSED_BY_PLAYER,
        PlayerDied = FALCON_CONTAINER_CLOSED_DEATH,
        PlayerLeft = FALCON_CONTAINER_CLOSED_LEFT,
        PlayerSpectating = FALCON_CONTAINER_CLOSED_SPECTATING,
        ServerClosed = FALCON_CONTAINER_CLOSED_BY_SERVER,
        UserBusy = FALCON_CONTAINER_CLOSED_USER_BUSY
    };

    /**
     * Slots kept in memory and shown to any number of players at once; the screens close when it is destroyed. Main
     * thread only.
     */
    class Container {
    public:
        using CloseHandler = std::function<void(const Player &, ContainerCloseReason)>;
        using WindowCloseHandler = std::function<void(const Player &)>;

        static constexpr uint32_t MAX_SIZE = FALCON_CONTAINER_MAX_SIZE;

        /** Whether the server has containers: from API 1.1.4 on. */
        static bool available() {
            return detail::offers(&FalconServerApi::playerCloseContainer);
        }

        /** nullopt for a size out of 1 to MAX_SIZE, or on a server without containers. */
        static std::optional<Container> create(uint32_t size) {
            if (!available())
                return std::nullopt;
            FalconContainer *handle = detail::api().containerCreate(detail::plugin(), size);
            if (handle == nullptr)
                return std::nullopt;
            return Container(handle);
        }

        Container(const Container &) = delete;

        Container &operator=(const Container &) = delete;

        Container(Container &&other) noexcept : mHandle(std::exchange(other.mHandle, nullptr)) {
        }

        Container &operator=(Container &&other) noexcept {
            std::swap(mHandle, other.mHandle);
            return *this;
        }

        ~Container() {
            if (mHandle != nullptr)
                detail::api().containerDestroy(detail::plugin(), mHandle);
        }

        uint32_t size() const {
            return detail::api().containerSize(mHandle);
        }

        std::optional<Item> item(uint32_t slot) const {
            return Item::adopt(detail::api().containerItem(mHandle, slot));
        }

        bool setItem(uint32_t slot, const Item &item) const {
            return detail::api().containerSetItem(mHandle, slot, item.handle()) != 0;
        }

        bool clearItem(uint32_t slot) const {
            return detail::api().containerSetItem(mHandle, slot, nullptr) != 0;
        }

        /** Whether the player's game version has the virtual container screen. */
        static bool supportedBy(const Player &player) {
            return available() && detail::api().playerSupportsContainers(player.handle()) != 0;
        }

        /** Shows it in the game's own chest style screen; onClose runs once, only when the screen opened. */
        ContainerOpenResult open(const Player &player, const std::string &title,
                                 CloseHandler onClose = nullptr) const {
            auto *stored = new CloseHandler(std::move(onClose));
            const FalconContainerOpenResult result = detail::api().playerOpenContainer(
                    detail::plugin(), player.handle(), mHandle, title.c_str(), &closeHandler, stored);
            if (result != FALCON_CONTAINER_OPENED)
                delete stored;
            return static_cast<ContainerOpenResult>(result);
        }

        /**
         * Shows it in a screen drawn from a block or an entity the client knows, as Player::openWindow does. Returns the
         * window, 0 while another one is open.
         */
        uint32_t openWindow(const Player &player, uint32_t containerType, const BlockPos &position,
                            WindowCloseHandler onClose = nullptr, int64_t actorUniqueId = -1) const {
            auto *stored = new WindowCloseHandler(std::move(onClose));
            const FalconWindowDescriptor descriptor{containerType, position.raw(), actorUniqueId, 0,
                                                    &closeWindowHandler, stored};
            const uint32_t window = detail::api().playerOpenContainerWindow(detail::plugin(), player.handle(), mHandle,
                                                                            &descriptor);
            if (window == 0)
                delete stored;
            return window;
        }

        /** Closes the player's screen on this container, opened either way. */
        bool close(const Player &player) const {
            return detail::api().playerCloseContainer(player.handle(), mHandle) != 0;
        }

        FalconContainer *handle() const {
            return mHandle;
        }

    private:
        explicit Container(FalconContainer *handle) : mHandle(handle) {
        }

        static void closeHandler(FalconPlayer *player, FalconContainerCloseReason reason, void *userData) {
            std::unique_ptr<CloseHandler> onClose(static_cast<CloseHandler *>(userData));
            if (*onClose)
                detail::guarded("A container close handler threw an exception",
                                [&] { (*onClose)(Player(player), static_cast<ContainerCloseReason>(reason)); });
        }

        static void closeWindowHandler(FalconPlayer *player, uint32_t, void *userData) {
            std::unique_ptr<WindowCloseHandler> onClose(static_cast<WindowCloseHandler *>(userData));
            if (*onClose)
                detail::guarded("A window close handler threw an exception", [&] { (*onClose)(Player(player)); });
        }

        FalconContainer *mHandle;
    };
}
