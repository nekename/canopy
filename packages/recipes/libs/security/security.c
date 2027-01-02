// The part of Apple's Security framework that programs use to check the certificates of servers, on top of OpenSSL.
// PureDarwin's SecureTransport and SecPKCS12Import, which also use OpenSSL, build on it.
#include <CoreFoundation/CoreFoundation.h>
#include <CoreFoundation/CFRuntime.h>
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#include <dispatch/dispatch.h>
#include <stdlib.h>
#include <string.h>

enum {
    errSecSuccess = 0, errSecUnimplemented = -4, errSecParam = -50, errSecAllocate = -108, errSecDecode = -26275, errSecNotAvailable = -25291,
    errSecItemNotFound = -25300, errSecHostNameMismatch = -67602, errSecInvalidExtendedKeyUsage = -67609,
    errSecCertificateExpired = -67818, errSecCertificateNotValidYet = -67819, errSecNotTrusted = -67843,
};
enum { kSecTrustResultInvalid = 0, kSecTrustResultUnspecified = 4, kSecTrustResultRecoverableTrustFailure = 5 };

#define TEXT(name, value) const CFStringRef name = CFSTR(value);
TEXT(kSecClass, "class")
TEXT(kSecClassGenericPassword, "genp")
TEXT(kSecClassInternetPassword, "inet")
TEXT(kSecClassCertificate, "cert")
TEXT(kSecClassKey, "keys")
TEXT(kSecClassIdentity, "idnt")
TEXT(kSecMatchLimit, "m_Limit")
TEXT(kSecMatchLimitOne, "m_LimitOne")
TEXT(kSecMatchLimitAll, "m_LimitAll")
TEXT(kSecMatchTrustedOnly, "m_TrustedOnly")
TEXT(kSecMatchSearchList, "m_SearchList")
TEXT(kSecMatchPolicy, "m_Policy")
TEXT(kSecReturnData, "r_Data")
TEXT(kSecReturnAttributes, "r_Attributes")
TEXT(kSecReturnRef, "r_Ref")
TEXT(kSecReturnPersistentRef, "r_PersistentRef")
TEXT(kSecValueData, "v_Data")
TEXT(kSecValueRef, "v_Ref")
TEXT(kSecAttrAccessible, "pdmn")
TEXT(kSecAttrAccessibleWhenUnlocked, "ak")
TEXT(kSecAttrAccessibleAfterFirstUnlock, "ck")
TEXT(kSecAttrAccessGroup, "agrp")
TEXT(kSecAttrAccount, "acct")
TEXT(kSecAttrComment, "icmt")
TEXT(kSecAttrDescription, "desc")
TEXT(kSecAttrGeneric, "gena")
TEXT(kSecAttrKeyClass, "kcls")
TEXT(kSecAttrKeyClassPrivate, "1")
TEXT(kSecAttrKeyType, "type")
TEXT(kSecAttrKeyTypeRSA, "42")
TEXT(kSecAttrKeyTypeECSECPrimeRandom, "73")
TEXT(kSecAttrLabel, "labl")
TEXT(kSecAttrPath, "path")
TEXT(kSecAttrPort, "port")
TEXT(kSecAttrProtocol, "ptcl")
TEXT(kSecAttrServer, "srvr")
TEXT(kSecAttrService, "svce")
TEXT(kSecAttrSynchronizable, "sync")
TEXT(kSecUseDataProtectionKeychain, "nleg")
TEXT(kSecPolicyAppleX509Basic, "1.2.840.113635.100.1.2")
TEXT(kSecPolicyAppleSSL, "1.2.840.113635.100.1.3")
TEXT(kSecPolicyOid, "SecPolicyOid")
TEXT(kSecPolicyName, "SecPolicyName")
TEXT(kSecPolicyClient, "SecPolicyClient")
TEXT(kSecCodeInfoEntitlementsDict, "entitlements-dict")

// Objects

typedef struct {
    CFRuntimeBase base;
    CFDataRef data;
    X509 *x509;
} *SecCertificateRef;

typedef struct {
    CFRuntimeBase base;
    CFStringRef oid, name;
    Boolean ssl, server;
} *SecPolicyRef;

typedef struct {
    CFRuntimeBase base;
    CFArrayRef certificates, policies, anchors, chain;
    Boolean anchorsOnly, dated;
    CFAbsoluteTime date;
    OSStatus status;
    uint32_t result;
} *SecTrustRef;

// A private RSA key, as in PKCS #1
typedef struct {
    CFRuntimeBase base;
    CFDataRef data;
} *SecKeyRef;

typedef struct {
    CFRuntimeBase base;
    SecCertificateRef certificate;
    SecKeyRef key;
} *SecIdentityRef;

static void release(CFTypeRef object) {
    if (object) CFRelease(object);
}

static void replace(CFArrayRef *field, CFArrayRef value) {
    release(*field);
    *field = value;
}

static void freeCertificate(CFTypeRef object) {
    SecCertificateRef c = (SecCertificateRef)object;
    release(c->data);
    X509_free(c->x509);
}

static void freePolicy(CFTypeRef object) {
    release(((SecPolicyRef)object)->oid);
    release(((SecPolicyRef)object)->name);
}

static void freeTrust(CFTypeRef object) {
    SecTrustRef t = (SecTrustRef)object;
    release(t->certificates);
    release(t->policies);
    release(t->anchors);
    release(t->chain);
}

static void freeKey(CFTypeRef object) {
    release(((SecKeyRef)object)->data);
}

static void freeIdentity(CFTypeRef object) {
    release(((SecIdentityRef)object)->certificate);
    release(((SecIdentityRef)object)->key);
}

static Boolean equalCertificates(CFTypeRef a, CFTypeRef b) {
    return CFEqual(((SecCertificateRef)a)->data, ((SecCertificateRef)b)->data);
}

static CFHashCode hashCertificate(CFTypeRef object) {
    return CFHash(((SecCertificateRef)object)->data);
}

#define CLASS(name, ...) \
    CFTypeID name##GetTypeID(void) { \
        static const CFRuntimeClass class = {.className = #name, __VA_ARGS__}; \
        static CFTypeID type; \
        static dispatch_once_t once; \
        dispatch_once(&once, ^{ type = _CFRuntimeRegisterClass(&class); }); \
        return type; \
    } \
    static name##Ref new##name(void) { \
        name##Ref object = (name##Ref)_CFRuntimeCreateInstance(NULL, name##GetTypeID(), sizeof(*object) - sizeof(CFRuntimeBase), NULL); \
        if (object) memset((char *)object + sizeof(CFRuntimeBase), 0, sizeof(*object) - sizeof(CFRuntimeBase)); \
        return object; \
    }
CLASS(SecCertificate, .finalize = freeCertificate, .equal = equalCertificates, .hash = hashCertificate)
CLASS(SecPolicy, .finalize = freePolicy)
CLASS(SecTrust, .finalize = freeTrust)
CLASS(SecKey, .finalize = freeKey)
CLASS(SecIdentity, .finalize = freeIdentity)

// There are never any of these.
typedef struct { CFRuntimeBase base; } *SecKeychainItemRef;
CLASS(SecKeychainItem)

static Boolean is(CFTypeRef object, CFTypeID type) {
    return object && CFGetTypeID(object) == type;
}

// Parameters that may be one object or an array of them
static CFArrayRef copyArray(CFTypeRef value, CFTypeID type) {
    CFArrayRef array = is(value, CFArrayGetTypeID()) ? CFArrayCreateCopy(NULL, value)
        : CFArrayCreate(NULL, &value, value ? 1 : 0, &kCFTypeArrayCallBacks);
    for (CFIndex i = 0; i < CFArrayGetCount(array); i++)
        if (!is(CFArrayGetValueAtIndex(array, i), type)) {
            CFRelease(array);
            return NULL;
        }
    return array;
}

// Certificates

static SecCertificateRef createCertificate(X509 *x509, CFDataRef data) {
    SecCertificateRef c = newSecCertificate();
    c->x509 = x509;
    if (data) {
        c->data = CFDataCreateCopy(NULL, data);
    } else {
        unsigned char *der = NULL;
        int size = i2d_X509(x509, &der);
        c->data = CFDataCreate(NULL, der, size);
        OPENSSL_free(der);
    }
    return c;
}

SecCertificateRef SecCertificateCreateWithData(CFAllocatorRef allocator, CFDataRef data) {
    if (!is(data, CFDataGetTypeID())) return NULL;
    const unsigned char *bytes = CFDataGetBytePtr(data), *end = bytes + CFDataGetLength(data);
    X509 *x509 = d2i_X509(NULL, &bytes, CFDataGetLength(data));
    if (x509 && bytes == end) return createCertificate(x509, data);
    X509_free(x509);
    return NULL;
}

CFDataRef SecCertificateCopyData(SecCertificateRef certificate) {
    return CFRetain(certificate->data);
}

CFStringRef SecCertificateCopySubjectSummary(SecCertificateRef certificate) {
    X509_NAME *subject = X509_get_subject_name(certificate->x509);
    int types[] = {NID_commonName, NID_organizationalUnitName, NID_organizationName}, entry = -1;
    for (int i = 0; i < 3 && entry < 0; i++) entry = X509_NAME_get_index_by_NID(subject, types[i], -1);
    unsigned char *text = NULL;
    if (entry < 0 || ASN1_STRING_to_UTF8(&text, X509_NAME_ENTRY_get_data(X509_NAME_get_entry(subject, entry))) < 0) return NULL;
    CFStringRef summary = CFStringCreateWithCString(NULL, (char *)text, kCFStringEncodingUTF8);
    OPENSSL_free(text);
    return summary;
}

// Keys, with which a program identifies itself

SecKeyRef SecKeyCreateWithData(CFDataRef data, CFDictionaryRef attributes, CFErrorRef *error) {
    const unsigned char *bytes = CFDataGetBytePtr(data);
    CFTypeRef type = CFDictionaryGetValue(attributes, kSecAttrKeyType), class = CFDictionaryGetValue(attributes, kSecAttrKeyClass);
    EVP_PKEY *parsed = type && CFEqual(type, kSecAttrKeyTypeRSA) && class && CFEqual(class, kSecAttrKeyClassPrivate)
        ? d2i_PrivateKey(EVP_PKEY_RSA, NULL, &bytes, CFDataGetLength(data)) : NULL;
    EVP_PKEY_free(parsed);
    if (error) *error = parsed ? NULL : CFErrorCreate(NULL, kCFErrorDomainOSStatus, errSecDecode, NULL);
    if (!parsed) return NULL;
    SecKeyRef key = newSecKey();
    key->data = CFDataCreateCopy(NULL, data);
    return key;
}

CFDataRef SecKeyCopyExternalRepresentation(SecKeyRef key, CFErrorRef *error) {
    if (error) *error = NULL;
    return CFRetain(key->data);
}

SecIdentityRef SecIdentityCreate(CFAllocatorRef allocator, SecCertificateRef certificate, SecKeyRef key) {
    SecIdentityRef identity = newSecIdentity();
    identity->certificate = (SecCertificateRef)CFRetain(certificate);
    identity->key = (SecKeyRef)CFRetain(key);
    return identity;
}

OSStatus SecIdentityCopyCertificate(SecIdentityRef identity, SecCertificateRef *certificate) {
    *certificate = (SecCertificateRef)CFRetain(identity->certificate);
    return errSecSuccess;
}

OSStatus SecIdentityCopyPrivateKey(SecIdentityRef identity, SecKeyRef *key) {
    *key = (SecKeyRef)CFRetain(identity->key);
    return errSecSuccess;
}

// Policies

static SecPolicyRef createPolicy(CFStringRef oid, Boolean ssl, Boolean server, CFStringRef name) {
    SecPolicyRef policy = newSecPolicy();
    policy->oid = CFRetain(oid);
    policy->name = name ? CFStringCreateCopy(NULL, name) : NULL;
    policy->ssl = ssl;
    policy->server = server;
    return policy;
}

SecPolicyRef SecPolicyCreateSSL(Boolean server, CFStringRef hostname) {
    return createPolicy(kSecPolicyAppleSSL, TRUE, server, hostname);
}

SecPolicyRef SecPolicyCreateBasicX509(void) {
    return createPolicy(kSecPolicyAppleX509Basic, FALSE, FALSE, NULL);
}

CFDictionaryRef SecPolicyCopyProperties(SecPolicyRef policy) {
    CFMutableDictionaryRef properties = CFDictionaryCreateMutable(NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFDictionarySetValue(properties, kSecPolicyOid, policy->oid);
    if (policy->name) CFDictionarySetValue(properties, kSecPolicyName, policy->name);
    if (policy->ssl && !policy->server) CFDictionarySetValue(properties, kSecPolicyClient, kCFBooleanTrue);
    return properties;
}

// Trust

OSStatus SecTrustCreateWithCertificates(CFTypeRef certificates, CFTypeRef policies, SecTrustRef *trust) {
    CFArrayRef c = copyArray(certificates, SecCertificateGetTypeID()), p = copyArray(policies, SecPolicyGetTypeID());
    if (!trust || !c || !p || !CFArrayGetCount(c)) {
        release(c);
        release(p);
        return errSecParam;
    }
    *trust = newSecTrust();
    (*trust)->certificates = c;
    (*trust)->policies = p;
    return errSecSuccess;
}

static OSStatus changed(SecTrustRef trust) {
    trust->result = kSecTrustResultInvalid;
    replace(&trust->chain, NULL);
    return errSecSuccess;
}

OSStatus SecTrustSetPolicies(SecTrustRef trust, CFTypeRef policies) {
    CFArrayRef p = copyArray(policies, SecPolicyGetTypeID());
    if (!p) return errSecParam;
    replace(&trust->policies, p);
    return changed(trust);
}

OSStatus SecTrustSetAnchorCertificates(SecTrustRef trust, CFArrayRef anchors) {
    CFArrayRef a = anchors ? copyArray(anchors, SecCertificateGetTypeID()) : NULL;
    if (anchors && !a) return errSecParam;
    replace(&trust->anchors, a);
    trust->anchorsOnly = anchors != NULL;
    return changed(trust);
}

OSStatus SecTrustSetAnchorCertificatesOnly(SecTrustRef trust, Boolean only) {
    trust->anchorsOnly = only;
    return changed(trust);
}

OSStatus SecTrustSetVerifyDate(SecTrustRef trust, CFDateRef date) {
    trust->dated = date != NULL;
    if (date) trust->date = CFDateGetAbsoluteTime(date);
    return changed(trust);
}

// Only evaluates local certificates in any case
OSStatus SecTrustSetNetworkFetchAllowed(SecTrustRef trust, Boolean allow) {
    return errSecSuccess;
}

// Revocation is not checked, so there is no use for the server's word on it.
OSStatus SecTrustSetOCSPResponse(SecTrustRef trust, CFTypeRef response) {
    return errSecSuccess;
}

static STACK_OF(X509) *stack(CFArrayRef certificates) {
    STACK_OF(X509) *result = sk_X509_new_null();
    for (CFIndex i = 0; result && certificates && i < CFArrayGetCount(certificates); i++)
        X509_add_cert(result, ((SecCertificateRef)CFArrayGetValueAtIndex(certificates, i))->x509, X509_ADD_FLAG_UP_REF);
    return result;
}

static OSStatus status(int error) {
    switch (error) {
    case X509_V_OK: return errSecSuccess;
    case X509_V_ERR_CERT_HAS_EXPIRED: return errSecCertificateExpired;
    case X509_V_ERR_CERT_NOT_YET_VALID: return errSecCertificateNotValidYet;
    case X509_V_ERR_HOSTNAME_MISMATCH:
    case X509_V_ERR_IP_ADDRESS_MISMATCH: return errSecHostNameMismatch;
    case X509_V_ERR_INVALID_PURPOSE: return errSecInvalidExtendedKeyUsage;
    default: return errSecNotTrusted;
    }
}

static Boolean setPolicy(X509_VERIFY_PARAM *parameters, SecPolicyRef policy) {
    if (!policy->ssl) return TRUE;
    if (!X509_VERIFY_PARAM_set_purpose(parameters, policy->server ? X509_PURPOSE_SSL_SERVER : X509_PURPOSE_SSL_CLIENT)) return FALSE;
    if (!policy->name) return TRUE;
    char name[256];
    if (!CFStringGetCString(policy->name, name, sizeof name, kCFStringEncodingASCII)) return FALSE;
    size_t length = strlen(name);
    if (length != CFStringGetLength(policy->name)) return FALSE; // a zero byte inside
    if (length && name[length - 1] == '.') name[--length] = 0;
    if (!length) return FALSE; // OpenSSL would take it as no name to check
    return X509_VERIFY_PARAM_set1_ip_asc(parameters, name) || X509_VERIFY_PARAM_set1_host(parameters, name, length);
}

static OSStatus check(SecTrustRef trust, SecPolicyRef policy) {
    OSStatus result = errSecAllocate;
    X509_STORE *store = X509_STORE_new();
    X509_STORE_CTX *context = X509_STORE_CTX_new();
    STACK_OF(X509) *certificates = stack(trust->certificates);
    if (!store || !context || !certificates) goto done;
    if (!trust->anchorsOnly) X509_STORE_load_file(store, "/etc/ssl/cert.pem");
    for (CFIndex i = 0; trust->anchors && i < CFArrayGetCount(trust->anchors); i++)
        X509_STORE_add_cert(store, ((SecCertificateRef)CFArrayGetValueAtIndex(trust->anchors, i))->x509);
    if (!X509_STORE_CTX_init(context, store, sk_X509_value(certificates, 0), certificates)) goto done;
    X509_VERIFY_PARAM *parameters = X509_STORE_CTX_get0_param(context);
    // An anchor need not be the root of its chain.
    X509_VERIFY_PARAM_set_flags(parameters, X509_V_FLAG_PARTIAL_CHAIN);
    X509_VERIFY_PARAM_set_auth_level(parameters, 2); // no SHA-1, nor RSA below 2048 bits
    if (trust->dated) X509_VERIFY_PARAM_set_time(parameters, trust->date + kCFAbsoluteTimeIntervalSince1970);
    if (policy && !setPolicy(parameters, policy)) {
        result = errSecHostNameMismatch;
        goto done;
    }
    int valid = X509_verify_cert(context);
    result = valid == 1 ? errSecSuccess : status(X509_STORE_CTX_get_error(context));
    if (valid != 1 && result == errSecSuccess) result = errSecNotTrusted;
    STACK_OF(X509) *chain = X509_STORE_CTX_get0_chain(context);
    CFMutableArrayRef array = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    for (int i = 0; i < sk_X509_num(chain); i++) {
        X509 *x509 = sk_X509_value(chain, i);
        X509_up_ref(x509);
        SecCertificateRef certificate = createCertificate(x509, NULL);
        CFArrayAppendValue(array, certificate);
        CFRelease(certificate);
    }
    replace(&trust->chain, array);
done:
    sk_X509_pop_free(certificates, X509_free);
    X509_STORE_CTX_free(context);
    X509_STORE_free(store);
    return result;
}

static void evaluate(SecTrustRef trust) {
    if (trust->result != kSecTrustResultInvalid) return;
    CFIndex count = CFArrayGetCount(trust->policies);
    trust->status = count ? errSecSuccess : check(trust, NULL);
    for (CFIndex i = 0; i < count && trust->status == errSecSuccess; i++)
        trust->status = check(trust, (SecPolicyRef)CFArrayGetValueAtIndex(trust->policies, i));
    trust->result = trust->status == errSecSuccess ? kSecTrustResultUnspecified : kSecTrustResultRecoverableTrustFailure;
}

CFStringRef SecCopyErrorMessageString(OSStatus status, void *reserved) {
    const char *text;
    switch (status) {
    case errSecSuccess: text = "No error."; break;
    case errSecParam: text = "One or more parameters passed to a function were not valid."; break;
    case errSecNotAvailable: text = "No keychain is available."; break;
    case errSecItemNotFound: text = "The specified item could not be found in the keychain."; break;
    case errSecHostNameMismatch: text = "The certificate is not valid for this name."; break;
    case errSecInvalidExtendedKeyUsage: text = "The certificate is not for this use."; break;
    case errSecCertificateExpired: text = "The certificate has expired."; break;
    case errSecCertificateNotValidYet: text = "The certificate is not valid yet."; break;
    case errSecNotTrusted: text = "The certificate is not trusted."; break;
    default: return CFStringCreateWithFormat(NULL, NULL, CFSTR("OSStatus %d"), (int)status);
    }
    return CFStringCreateWithCString(NULL, text, kCFStringEncodingUTF8);
}

bool SecTrustEvaluateWithError(SecTrustRef trust, CFErrorRef *error) {
    if (error) *error = NULL;
    evaluate(trust);
    if (trust->status == errSecSuccess) return true;
    if (error) {
        const void *key = kCFErrorLocalizedDescriptionKey, *text = SecCopyErrorMessageString(trust->status, NULL);
        *error = CFErrorCreateWithUserInfoKeysAndValues(NULL, kCFErrorDomainOSStatus, trust->status, &key, &text, 1);
        CFRelease(text);
    }
    return false;
}

OSStatus SecTrustEvaluate(SecTrustRef trust, uint32_t *result) {
    evaluate(trust);
    if (result) *result = trust->result;
    return errSecSuccess;
}

OSStatus SecTrustGetTrustResult(SecTrustRef trust, uint32_t *result) {
    *result = trust->result;
    return errSecSuccess;
}

CFArrayRef SecTrustCopyCertificateChain(SecTrustRef trust) {
    evaluate(trust);
    return trust->chain ? CFRetain(trust->chain) : NULL;
}

CFIndex SecTrustGetCertificateCount(SecTrustRef trust) {
    evaluate(trust);
    return trust->chain ? CFArrayGetCount(trust->chain) : 0;
}

SecCertificateRef SecTrustGetCertificateAtIndex(SecTrustRef trust, CFIndex index) {
    return index >= 0 && index < SecTrustGetCertificateCount(trust) ? (SecCertificateRef)CFArrayGetValueAtIndex(trust->chain, index) : NULL;
}

// The system's certificates, which users cannot change

OSStatus SecTrustCopyAnchorCertificates(CFArrayRef *anchors) {
    CFMutableArrayRef array = CFArrayCreateMutable(NULL, 0, &kCFTypeArrayCallBacks);
    BIO *file = BIO_new_file("/etc/ssl/cert.pem", "r");
    for (X509 *x509; file && (x509 = PEM_read_bio_X509(file, NULL, NULL, NULL));) {
        SecCertificateRef certificate = createCertificate(x509, NULL);
        CFArrayAppendValue(array, certificate);
        CFRelease(certificate);
    }
    BIO_free(file);
    *anchors = array;
    return errSecSuccess;
}

OSStatus SecTrustSettingsCopyCertificates(uint32_t domain, CFArrayRef *certificates) {
    if (domain == 2) return SecTrustCopyAnchorCertificates(certificates);
    *certificates = NULL;
    return -25263; // errSecNoTrustSettings
}

OSStatus SecTrustSettingsCopyTrustSettings(SecCertificateRef certificate, uint32_t domain, CFArrayRef *settings) {
    *settings = NULL;
    return errSecItemNotFound;
}

// There is no keychain.

OSStatus SecItemCopyMatching(CFDictionaryRef query, CFTypeRef *result) {
    if (result) *result = NULL;
    return errSecItemNotFound;
}

OSStatus SecItemAdd(CFDictionaryRef attributes, CFTypeRef *result) {
    if (result) *result = NULL;
    return errSecNotAvailable;
}

OSStatus SecItemUpdate(CFDictionaryRef query, CFDictionaryRef attributes) {
    return errSecItemNotFound;
}

OSStatus SecItemDelete(CFDictionaryRef query) {
    return errSecItemNotFound;
}

// The older interface to the keychain
#define NO_KEYCHAIN(name) OSStatus name(void) { return errSecNotAvailable; }
NO_KEYCHAIN(SecKeychainAddGenericPassword)
NO_KEYCHAIN(SecKeychainCopyDefault)
NO_KEYCHAIN(SecKeychainCopyDomainDefault)
NO_KEYCHAIN(SecKeychainFindGenericPassword)
NO_KEYCHAIN(SecKeychainItemDelete)
NO_KEYCHAIN(SecKeychainItemFreeContent)
NO_KEYCHAIN(SecKeychainItemModifyAttributesAndData)
NO_KEYCHAIN(SecKeychainOpen)

// Neither are there signatures of code, or other formats of certificates and keys.
#define UNIMPLEMENTED(name) OSStatus name(void) { return errSecUnimplemented; }
UNIMPLEMENTED(SecCodeCopySigningInformation)
UNIMPLEMENTED(SecStaticCodeCreateWithPath)
UNIMPLEMENTED(SecItemImport)

// Random numbers

const void *const kSecRandomDefault = NULL;

int SecRandomCopyBytes(const void *generator, size_t count, void *bytes) {
    arc4random_buf(bytes, count);
    return errSecSuccess;
}
