# AES

The Advanced Encryption Standard (AES) is an algorithm that uses the same key to
encrypt and decrypt protected data. Instead of a single round of encryption,
data is put through several rounds of substitution, transposition, and mixing to
make it harder to compromise.

AES can be encrypted with 128 / 192 / 256 bit keys.
Further it can be combined with CBC (Cipher block chaining) to enhance security.


### Terminologies
- `passphrase` a password for encryption
- `plaintext` data blob that is to be encrypted
- `ciphertext` encrypted data blob
- `Salt` 8 byte random number, this enhances security as it creates randomness in ciphertext

### Encryption flow
- Encryption inputs - passphrase (in our case AccessKey), salt
  - passphrase is constant (symmetric key)
  - Salt is randomly generated
- PBKDF2 is used to generate a 48 byte hash (HMAC) from passphrase, & salt
- In HMAC consider first 32 bytes is considered as Key & next 16 bytes are considered as IV
- Above Key and IV is fed to AES encryptor, along with plaintext (in our case zipped content) to create cyphertext
- AccessID and Salt is written to encrypted file, followed by ciphertext

### Decryption & Decompression flow
- Extract AccessID from encrypted file (Bytes 0 - 7)
- Check if it's a known AccessID
  - If yes passphrase is the corresponding AccessKey
  - If no abort, with error `Unknown AccessID`
- Extract Salt from encrypted file (Bytes 8 - 16)
- PBKDF2 is used to generate a 48 byte hash (HMAC) from passphrase, & salt
- In HMAC consider first 32 bytes is considered as Key & next 16 bytes are considered as IV
- Above Key and IV is fed to AES decryptor, along with ciphertext (Bytes 16 to eof) to create plaintext (in our case zipped content)
- In plaintext check for zip `magic` number to identify compression algorithm
  - If compression algorithm is known & decompressFlag is set (enabled by default), decompress the file

#### Decrypt Command

```
Usage of ./bin/decrypt:
  -no-decompress
    	disable decompression after decryption
  -v	enables logging

decrypt /path/to/folder/containing/encrypted/files

```

Note: On windows use `decrypt.exe`
