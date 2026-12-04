#include <gmssl/tls.h>

#include <stdio.h>

static int cache_ticket(void *user, int cipher_suite, const uint8_t psk[32],
                        uint32_t lifetime, uint32_t age_add,
                        const uint8_t *ticket, size_t ticket_len)
{
    unsigned *calls = user;
    (void)cipher_suite;
    (void)psk;
    (void)lifetime;
    (void)age_add;
    (void)ticket;
    (void)ticket_len;
    ++*calls;
    return 1;
}

int main(void)
{
    static const uint8_t ticket[656] = {1};
    static const uint8_t nonce[] = {1};
    TLS_CONNECT client = {0};
    uint8_t record[1024] = {0};
    size_t record_len = 0;
    unsigned cached = 0;

    client.protocol = TLS_protocol_tls13;
    client.cipher_suite = TLS_cipher_aes_128_gcm_sha256;
    client.session_received = cache_ticket;
    client.session_received_user = &cached;

    if (tls_record_set_protocol(record, TLS_protocol_tls12) != 1 ||
        tls13_record_set_handshake_new_session_ticket(record, &record_len, 300, 1,
            nonce, sizeof(nonce), ticket, sizeof(ticket), NULL, 0) != 1)
        return 1;
    if (tls13_process_new_session_ticket(&client, record) != 1)
        return 2;
    if (cached != 0 || client.new_session_ticket != 0)
        return 3;

    puts("GmSSL TLS 1.3 client ticket capacity contract: PASS");
    return 0;
}
