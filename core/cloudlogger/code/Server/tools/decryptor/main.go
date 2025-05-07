/******************************************************************************
 * Copyright (c) Synamedia Limited 2023
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Synamedia Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with Synamedia Limited.
 * Use of this material without an express license from Synamedia Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *****************************************************************************/
package main

import (
	"archive/zip"
	"bytes"
	"compress/gzip"
	"encoding/json"
	"flag"
	"fmt"
	log "log/slog"
	"os"
	"path/filepath"
	"reflect"
	"strings"

	"crypto/aes"
	"crypto/cipher"
	"crypto/sha256"

	"golang.org/x/crypto/pbkdf2"
)

// project : this fields exists only for documentation
// status : this fields exists only for documentation
// access_id : identifier for access key should be exactly 8bytes long
// access_key: is the passphrase (symmetric key)
//            example generation `openssl rand -base64 12`

// Note: as of cloudlogger phase 1, product profile will be enabled and used for both Astro & BeIN
var HEADERS_LIST = `
{
    "headers": [
        {
            "project": "IVP Product",
            "status": "used, active as of 24/22/2023",
            "access_id": "IVP_0001",
            "access_key": "Vcp6zbbXCgzSAZX9"
        },
        {
            "project": "Astro",
            "status": "unused, only an example",
            "access_id": "Astro_01",
            "access_key": "acw0niutObvt32BH"
        },
        {
            "project": "BeIN",
            "status": "unused, only an example",
            "access_id": "beIN_001",
            "access_key": "w5pvXPH4JEZKjunu"
        }
    ]
}`

type Header struct {
	AccessID  string `json:"access_id"`
	AccessKey string `json:"access_key"`
}

type HeaderList struct {
	Headers []Header `json:"headers"`
}

func (p *HeaderList) find(id string) (Header, bool) {
	for _, header := range p.Headers {
		if header.AccessID == id {
			return header, true
		}
	}
	return Header{}, false
}

// var headerList HeaderList
var headerList HeaderList

func isGzip(buf []byte) bool {
	ok := reflect.DeepEqual(buf[:3], []byte{0x1f, 0x8b, 0x08})
	log.Info("check if", "Gzip", ok)
	return ok
}

func isZip(buf []byte) bool {
	ok := reflect.DeepEqual(buf[:4], []byte{0x50, 0x4b, 0x03, 0x04})
	log.Info("check if", "Zip", ok)
	return ok
}

func isCompressed(buf []byte) bool {
	return isGzip(buf) || isZip(buf)
}

func decompressZip(buf []byte, dst string) error {
	reader, err := zip.NewReader(bytes.NewReader(buf), int64(len(buf)))
	if err != nil {
		log.Info("Zip header", "magic", fmt.Sprintf("%X", buf[:2]))
		log.Error("Zip reader create failed", "err", err)
		return err
	}

	for _, file := range reader.File {

		// do {} while (false);
		for ok := true; ok; ok = false {
			if file.Mode().IsDir() {
				// only individual file unzip handled for now
				return fmt.Errorf("unzip for dir, not handled yet")
			}

			// since we are unziping, remove extensions
			dst = strings.TrimRight(dst, ".zip")

			// ofs = out file stream
			ofs, err := os.Create(dst)
			if err != nil {
				return err
			}

			// ifs = input file stream
			ifs, err := file.Open()

			if err != nil {
				return err
			}

			ofs.ReadFrom(ifs)
			fmt.Println("decrypt & unzip ...", dst)
			return nil
		}
	}
	return fmt.Errorf("empty zip")
}

func decompressGzip(buf []byte, dst string) error {
	reader, err := gzip.NewReader(bytes.NewReader(buf))
	if err != nil {
		log.Info("Gzip header", "magic", fmt.Sprintf("%X", buf[:3]))
		log.Error("Gzip reader create failed", "err", err)
		return err
	}

	// since we are unGziping, remove extensions
	dst = strings.TrimRight(dst, ".gz")

	// ofs = out file stream
	ofs, err := os.Create(dst)
	if err != nil {
		return err
	}

	_, err = ofs.ReadFrom(reader)
	if err != nil {
		log.Error("gzip extract failed", "err", err)
		return err
	}

	fmt.Println("decrypt & unGzip ...", dst)
	return nil
}

func decompress(buf []byte, dest string) error {
	if isGzip(buf) {
		return decompressGzip(buf, dest)
	} else if isZip(buf) {
		return decompressZip(buf, dest)
	} else {
		return fmt.Errorf("unknown compression format")
	}
}

func decrypt(enc string) error {
	ciphertext, err := os.ReadFile(enc)
	if err != nil {
		return err
	}

	id := string(ciphertext[:8])

	if header, ok := headerList.find(id); ok {
		salt := ciphertext[8:16]

		// Parameters
		keyLen := 32 // AES-256 key length

		// Derive Key using PBKDF2
		derivedKey := pbkdf2.Key([]byte(header.AccessKey), salt, 1, keyLen+aes.BlockSize, sha256.New)

		key := derivedKey[:keyLen]
		iv := derivedKey[keyLen:]

		// Print derived key, salt, and IV
		log.Info("AES", "salt", fmt.Sprintf("%X", salt))
		log.Info("AES", "key", fmt.Sprintf("%X", key))
		log.Info("AES", "iv", fmt.Sprintf("%X", iv))

		// Create a new AES block cipher
		block, err := aes.NewCipher(key)
		if err != nil {
			return err
		}

		// Create a cipher block mode with the IV
		mode := cipher.NewCBCDecrypter(block, iv)

		// trim salt
		ciphertext = ciphertext[16:]

		// Decrypt the data
		mode.CryptBlocks(ciphertext, ciphertext)

		plaintext, err := PKCS7Unpad(ciphertext)
		if err != nil {
			return err
		}

		dst := strings.TrimRight(enc, ".enc")

		// check if file is compressed ?
		if decompressOpts && isCompressed(plaintext) {
			return decompress(plaintext, dst)
		}

		os.WriteFile(dst, plaintext, 0644)
		fmt.Println("decrypt done ...", dst)
		return nil
	}
	return fmt.Errorf("Unknown AccessID %s", id)
}

var verboseOpts bool
var decompressOpts bool

func main() {

	verboseFlag := flag.Bool("v", false, "enables logging")
	ndecopmpressFlag := flag.Bool("no-decompress", false, "disable decompression after decryption")

	flag.Parse()

	verboseOpts = *verboseFlag
	decompressOpts = !(*ndecopmpressFlag)

	args := flag.Args()

	if len(args) == 0 {
		fmt.Println("missing args\nUsage: [OPTION..] [FILE/DIR]\n")
		fmt.Println("decrypt version 0.1")
		flag.PrintDefaults()
		os.Exit(1)
	}

	src := args[0]

	logLevel := log.LevelError

	if verboseOpts {
		logLevel = log.LevelDebug
	}

	// logger
	opts := &log.HandlerOptions{
		Level:     logLevel,
		AddSource: true,
	}

	var handler log.Handler = log.NewTextHandler(os.Stdout, opts)

	log.SetDefault(log.New(handler))

	log.Info("decrypt v0.1")

	info, err := os.Stat(src)

	if err != nil {
		log.Error("arg check", "err", err)
		os.Exit(1)
	}

	if err := json.Unmarshal([]byte(HEADERS_LIST), &headerList); err != nil {
		log.Error("headers list parse", "err", err)
		os.Exit(1)
	}

	if info.IsDir() {
		if dirs, err := os.ReadDir(src); err != nil {
			log.Error("dir listing failed", "err", err)
			os.Exit(1)
		} else {
			for _, entry := range dirs {
				if entry.Type().IsRegular() && filepath.Ext(entry.Name()) == ".enc" {
					enc := filepath.Join(src, entry.Name())
					if err := decrypt(enc); err != nil {
						log.Error("decrypt failed", "err", err, "enc file", enc)
						break
					}
				}
				// TODO: check if Dir, & depth < 2
			}
		}
	} else {
		if filepath.Ext(src) == ".enc" {
			if err := decrypt(src); err != nil {
				log.Error("decrypt failed", "err", err)
				os.Exit(1)
			}
		} else {
			log.Error("exected .enc", "file", src)
			os.Exit(1)
		}
	}
}

// PKCS7Unpad removes padding from the decrypted data
func PKCS7Unpad(data []byte) ([]byte, error) {
	if len(data) == 0 {
		return nil, fmt.Errorf("empty input")
	}
	padding := int(data[len(data)-1])
	if padding > aes.BlockSize || padding == 0 {
		return nil, fmt.Errorf("invalid padding")
	}
	return data[:len(data)-padding], nil
}
