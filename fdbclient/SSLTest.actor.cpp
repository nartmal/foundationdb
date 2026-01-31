#include "fdbclient/NativeAPI.actor.h"
#include "flow/flow.h"
#include "flow/network.h"
#include "flow/IConnection.h"
#include "flow/TLSConfig.actor.h"
#include <cstdio>
#include "flow/actorcompiler.h" // This must be the last #include

extern TLSConfig tlsConfig;
constexpr const char* CA_CERT_PATH = "/etc/ssl/certs/palantir-ca-bundle.crt";

ACTOR Future<Void> testConnection(std::string hostname, std::string port) {
	try {
		printf("Testing %s:%s...\n\n", hostname.c_str(), port.c_str());
		printf("Calling INetworkConnections::connect()...\n");
		Reference<IConnection> conn = wait(INetworkConnections::net()->connect(hostname, port, true));
		printf("✓ TCP connection established to peer address: %s\n", conn->getPeerAddress().toString().c_str());
		printf("Performing TLS handshake...\n");
		wait(conn->connectHandshake());
		printf("✓ TLS handshake completed!\n");
	} catch (Error& e) {
		printf("✗ Connection FAILED\n");
		printf("  Error: %s (code %d)\n", e.what(), e.code());
	}
	printf("\n\n");
	return Void();
}

ACTOR Future<Void> stopNetworkAfter() {
	wait(testConnection("www.google.com", "443"));
	// what www.google.com resolves to and isn't mentioned on certificate.
	// this will succeed without SSL_set1_host/SSL_set_hostflags in Net2.actor.cpp
	wait(testConnection("142.251.46.164", "443"));
	g_network->stop();
	return Void();
}

int main(int argc, char** argv) {
	printf("Using CA certificates from: %s\n", CA_CERT_PATH);
	tlsConfig.setCAPath(CA_CERT_PATH);

	setupNetwork(0, UseMetrics::False);
	auto void_ = stopNetworkAfter();
	runNetwork();
	return 0;
}
