#!/bin/bash -e
#
# Purpose: Pack a Chromium extension directory into crx format
#* 2 flow’s to be used for CMAF packages signing.
#
#* Flow 1 : Signing of CMAF packages which contains CISCO specific middleware components, Ex# Cobalt, Blink Browser etc.
#* 1. CISCO specific CMAF packages will be signed using iSET tool and signature will be embedded in the CRX header along with CMAF package.
#* 2. In public key section of crx header, we will put some special token to indicate that it’s not an actual public key and it will signal the verifier to use hardcoded public key to verify the signature of package.
#* 3. No need of  X509 certificate and certificate signature check for CISCO specific CMAF packages
#* 4. Verifier will have hardcoded public keys , hence API VGC_AI_CheckApplicationSignature needs to be enhanced to handle the same.
#
#
#* Flow 2: Signing of CMAF packages which contains 3rd party applications.
#* 1. CISCO SSL server will be used to generate the  X509 certificate which will contains the public keys
#* 2. Certificate will be signed using iSet and verifier will verify the signature of certificate on STB by using public key available with verifier
#* 3. Applications will be signed by CISCO SSL server, not by iSet ?? Need to check based on AI’s.


usage()
{
    echo "*******************************************************************************************"
    echo "-------------------------------------------------------------------------------------------"
    echo "Usage: crxmake.sh <package_path signing_type>"
    echo "-------------------------------------------------------------------------------------------"
    echo "package_path => package folder path contains all required files"
    echo "signing_type => type of the sigining either in 'CiscoAppSign' or 'ThirdPartyAppSign'"
    echo -e "In provided package_path should contains following files based on signing_type option\n\
CiscoAppSign => CMAF package zip and signature of the zip files\n\
ThirdPartyAppSign => CMAF package zip, signature of the zip, \n\
                     certificate and signature of the certificate files"
    echo "-------------------------------------------------------------------------------------------"
    echo "Files should be in below extension formats"
    echo "zip file: *.zip, prefix string should be same as base folder name of argument 'package_path'"
    echo "zip signature file: *.pem, prefix string should be same as base folder name of argument 'package_path'"
    echo "certificate file: *.cer, prefix string could be anything"
    echo "certificate signature file: *.pem, prefix string should be same as certificate file prefix string"
    echo "-------------------------------------------------------------------------------------------"
    echo "*******************************************************************************************"
}

byte_swap() {
    # Take "abcdefgh" and return it as "ghefcdab"
    echo "${1:6:2}${1:4:2}${1:2:2}${1:0:2}"
}

createThirdPartyAppSignPackage() {
    echo "entering into createCiscoAppSignPackage"
    version_hex="0100 0000" # version 1, Flow 2
    certificate=`ls *.cer`
    certificate_sign=`echo $certificate | awk -F'.cer' '{print $1}'`
    certificate_sign="$certificate_sign.pem"
    echo "certificate file: $certificate"
    echo "certificate sign file: $certificate_sign"
    #ls -al *
    #printf '%08x\n' $(ls -l "$sig" | awk '{print $5}')
    cert_len=$(ls -l "$certificate" | awk '{print $5}')
    cert_len_hex=$(byte_swap $(printf '%08x\n' $cert_len))
    cert_sign_len=$(ls -l "$certificate_sign" | awk '{print $5}')
    cert_sign_len_hex=$(byte_swap $(printf '%08x\n' $cert_sign_len))
    echo "certificate file length in hexa: $cert_len, $cert_len_hex"
    public_key_len=$(expr 8 + $cert_len + $cert_sign_len)
    public_key_len_hex=$(byte_swap $(printf '%08x\n' $public_key_len))
    echo "cumulative public key lenght: $public_key_len, $public_key_len_hex"
    #echo "cert_len: $cert_len, cert_sig_len: $cert_sign_len, public_key_len: $public_key_len"

    #echo "$sig_len_hex"
    #echo "$crmagic_hex $version_hex $public_key_len_hex $zip_sig_len_hex" | xxd -r -p
    #echo "$cert_len_hex $cert_sign_len_hex" | xxd -r -p
    echo "=================="
    #cat "$sig" "$zip"
    (
    echo "$crmagic_hex $version_hex $public_key_len_hex $zip_sig_len_hex $cert_len_hex $cert_sign_len_hex" | xxd -r -p
    #  echo "$cert_len_hex $cert_sign_len_hex" | xxd -r -p
    cat "$certificate" "$certificate_sign" "$zip_file_sign" "$zip_file_name"
    ) > "$crx_file_name"
    echo "Wrote $crx_file_name"
    echo "end of createCiscoAppSignPackage"
}

createCiscoAppSignPackage() {
    echo "entering into createThirdPartyAppSignPackage"
    version_hex="0200 0000" # version 2, Flow 1
    public_key="Embedded" #hard coded embedded public key
    public_key_len=${#public_key}
    public_key_len_hex=$(byte_swap $(printf '%08x\n' $public_key_len))
#    echo "$crmagic_hex $version_hex $public_key_len_hex $zip_sig_len_hex"
    (
    echo "$crmagic_hex $version_hex $public_key_len_hex $zip_sig_len_hex" | xxd -r -p
    echo -n "$public_key"
    cat "$zip_file_sign" "$zip_file_name"
    ) > "$crx_file_name"
    echo "Wrote $crx_file_name"
    echo "end of createThirdPartyAppSignPackage"
}

if test $# -ne 2; then
    usage
    exit 1
fi

package_path=$1
echo "pacckage path: $package_path"
base_file_name=`echo $package_path | awk -F'/' '{print $(NF)}'`
echo "baseFileName: $base_file_name"

cd "$package_path"

crmagic_hex="4372 3234" # Cr24

crx_file_name="$base_file_name.crx"
zip_file_name="$base_file_name.zip"
zip_file_sign="$base_file_name.pem"
zip_sig_len_hex=$(byte_swap $(printf '%08x\n' $(ls -l "$zip_file_sign" | awk '{print $5}')))


case $2 in
    CiscoAppSign)
    echo "Cisco App Signing CRX creation"
    createCiscoAppSignPackage
    exit 1
    ;;
    ThirdPartyAppSign)
    echo "Third party App Signing CRX creation"
    createThirdPartyAppSignPackage
    exit 1
    ;;
    *)
    echo "unknown option: $2"
    usage
    exit 1
    ;;
esac

