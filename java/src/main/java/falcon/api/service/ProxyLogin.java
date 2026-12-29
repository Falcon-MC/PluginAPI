package falcon.api.service;

/**
 * A login that came through a proxy of trusted-proxies: the XUID the proxy signed in the login token, empty without
 * one, and the client data, a JSON object where the proxy writes who the player is.
 */
public record ProxyLogin(String tokenXuid, String clientData) {
}
