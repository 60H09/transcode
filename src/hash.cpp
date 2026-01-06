#include "hash.h"
#include <openssl/evp.h>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <iostream>
#include <stdexcept>

using namespace std;
string compute_sha256(const string& filePath) {

    // Open file in binary mode
    ifstream file(filePath, ios::binary);
    if (!file) {
        throw runtime_error("Cannot open file for hashing");
    }

    // Create a message-digest context
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        throw runtime_error("EVP_MD_CTX_new failed");
    }

    // Initialize SHA-256 algorithm
    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1) {
        EVP_MD_CTX_free(ctx);
        throw runtime_error("EVP_DigestInit_ex failed");
    }

    // Buffer for streaming file contents
    const size_t buffer_size = 8192;
    char buffer[buffer_size];

    // Read file chunk by chunk
    while (file.good()) {
        file.read(buffer, buffer_size);
        streamsize bytes_read = file.gcount();

        // Feed bytes into hash
        if (bytes_read > 0) {
            EVP_DigestUpdate(ctx, buffer, bytes_read);
        }
    }

    // Buffer to store final hash
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len = 0;

    // Finalize hashing
    if (EVP_DigestFinal_ex(ctx, hash, &hash_len) != 1) {
        EVP_MD_CTX_free(ctx);
        throw runtime_error("EVP_DigestFinal_ex failed");
    }

    // Free crypto context
    EVP_MD_CTX_free(ctx);

    // Convert binary hash → hex string
    ostringstream result;
    for (unsigned int i = 0; i < hash_len; i++) {
        result << hex
               << setw(2)
               << setfill('0')
               << static_cast<int>(hash[i]);
    }

    return result.str();
}
