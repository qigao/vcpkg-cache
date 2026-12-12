#include <gmssl/tls.h>

#include <stdio.h>

static int check_client_offers(void)
{
	const int policy[] = { TLS_protocol_tls13, TLS_protocol_tls12 };
	/* Unknown values may precede, follow or separate supported versions. */
	const uint8_t mixed[] = { 10, 0xba, 0xba, 3, 3, 0x12, 0x34, 3, 4, 0xda, 0xda };
	const uint8_t legacy[] = { 4, 0x3a, 0x3a, 3, 3 };
	const uint8_t unknown[] = { 2, 0xea, 0xea };
	const uint8_t truncated[] = { 3, 3, 4, 0x3a };
	const uint8_t trailing[] = { 2, 3, 4, 0 };
	int common[2];
	size_t count = 0;

	if (tls13_process_client_supported_versions(mixed, sizeof(mixed),
		policy, 2, common, &count, 2) != 1 || count != 2
		|| common[0] != TLS_protocol_tls13 || common[1] != TLS_protocol_tls12) return 14;
	if (tls13_process_client_supported_versions(legacy, sizeof(legacy),
		policy, 2, common, &count, 2) != 1 || count != 1
		|| common[0] != TLS_protocol_tls12) return 15;
	if (tls13_process_client_supported_versions(legacy, sizeof(legacy),
		policy, 1, common, &count, 2) != 0 || count != 0) return 16;
	if (tls13_process_client_supported_versions(unknown, sizeof(unknown),
		policy, 2, common, &count, 2) != 0 || count != 0) return 17;
	if (tls13_process_client_supported_versions(truncated, sizeof(truncated),
		policy, 2, common, &count, 2) != -1) return 18;
	if (tls13_process_client_supported_versions(trailing, sizeof(trailing),
		policy, 2, common, &count, 2) != -1) return 19;
	return 0;
}

int main(void)
{
	int result = check_client_offers();
	if (result) return result;
	TLS_CTX ctx;
	TLS_CTX server_ctx;
	TLS_CONNECT conn;
	const int cipher_suites[] = {
		TLS_cipher_aes_128_gcm_sha256,
		TLS_cipher_ecdhe_ecdsa_with_aes_128_gcm_sha256,
	};
	const int group = TLS_curve_secp256r1;
	const int sig_algs[] = {
		TLS_sig_rsa_pss_rsae_sha256,
		TLS_sig_rsa_pkcs1_sha256,
		TLS_sig_ecdsa_secp256r1_sha256,
	};

	if (tls_ctx_init(&ctx, TLS_protocol_tls13, TLS_client_mode) != 1) return 1;
	if (tls_ctx_set_protocol_range(&ctx, TLS_protocol_tls12, TLS_protocol_tls13) != 1) return 2;
	if (ctx.min_protocol != TLS_protocol_tls12 || ctx.max_protocol != TLS_protocol_tls13) return 3;
	if (ctx.supported_versions_cnt != 2
		|| ctx.supported_versions[0] != TLS_protocol_tls13
		|| ctx.supported_versions[1] != TLS_protocol_tls12) return 4;
	if (tls_ctx_set_cipher_suites(&ctx, cipher_suites,
		sizeof(cipher_suites)/sizeof(cipher_suites[0])) != 1) return 5;
	if (tls_ctx_set_supported_groups(&ctx, &group, 1) != 1) return 6;
	if (tls_ctx_set_signature_algorithms(&ctx, sig_algs,
		sizeof(sig_algs)/sizeof(sig_algs[0])) != 1) return 7;
	if (ctx.signature_algorithms_cnt != 3
		|| ctx.signature_algorithms[0] != TLS_sig_rsa_pss_rsae_sha256
		|| ctx.signature_algorithms[1] != TLS_sig_rsa_pkcs1_sha256
		|| ctx.signature_algorithms[2] != TLS_sig_ecdsa_secp256r1_sha256) return 8;
	if (tls_init(&conn, &ctx) != 1) return 9;
	if (conn.protocol != TLS_protocol_tls13) return 10;
	tls_cleanup(&conn);
	tls_ctx_cleanup(&ctx);

	if (tls_ctx_init(&server_ctx, TLS_protocol_tls13, TLS_server_mode) != 1) return 11;
	if (tls_ctx_set_protocol_range(&server_ctx, TLS_protocol_tls12, TLS_protocol_tls13) != 1) return 12;
	if (server_ctx.min_protocol != TLS_protocol_tls12
		|| server_ctx.max_protocol != TLS_protocol_tls13
		|| server_ctx.supported_versions_cnt != 2
		|| server_ctx.supported_versions[0] != TLS_protocol_tls13
		|| server_ctx.supported_versions[1] != TLS_protocol_tls12) return 13;
	tls_ctx_cleanup(&server_ctx);

	puts("GmSSL TLS client/server version-range contract: PASS");
	return 0;
}
