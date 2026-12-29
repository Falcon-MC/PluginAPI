package falcon.api.service;

/**
 * The player's own address, without a port: the server refuses the login when it is not an address. The XUID only for
 * an Xbox account the proxy checked, else empty.
 */
public record ProxyPlayer(String address, String xuid) {
}
