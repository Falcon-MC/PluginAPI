package falcon.api.service;

import java.util.Optional;

@FunctionalInterface
public interface ProxyReader {
    Optional<ProxyPlayer> read(ProxyLogin login);
}
