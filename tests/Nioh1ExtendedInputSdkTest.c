#include "Nioh1ExtendedInputSdk.h"

#include <stdio.h>
#include <string.h>

static const char Version[] = "1.24.8.0";
static const char Digest[] = "0C3508C6B4D0696D84423949DF9FACCB3F9C6D93833854E1E17A78D66DEFC389";

typedef struct TestHost {
    const N1EI_QueryCallbacksV1* queries;
    int accept_registration;
    unsigned registrations;
    unsigned unregistrations;
} TestHost;

static int check(int condition, const char* message) {
    if (!condition) fprintf(stderr, "%s\n", message);
    return condition;
}

static N1EI_TextView text_view(const char* value) {
    N1EI_TextView view = {value, value ? strlen(value) : 0};
    return view;
}

static int equals_text(N1EI_TextView view, const char* expected) {
    return view.data && view.length == strlen(expected) && memcmp(view.data, expected, view.length) == 0;
}

static int register_queries(void* context, const N1EI_QueryCallbacksV1* queries) {
    TestHost* host = context;
    if (!host->accept_registration || host->queries || !queries ||
        queries->abi_version != N1EI_SDK_ABI_VERSION || queries->struct_size < sizeof(*queries) ||
        !queries->can_capture || !queries->display_name) return 0;

    host->queries = queries;
    ++host->registrations;
    return 1;
}

static void unregister_queries(void* context, const N1EI_QueryCallbacksV1* queries) {
    TestHost* host = context;
    if (host->queries == queries) {
        host->queries = NULL;
        ++host->unregistrations;
    }
}

static N1EI_HostV1 host_definition(TestHost* host) {
    N1EI_HostV1 definition = {N1EI_SDK_ABI_VERSION, sizeof(N1EI_HostV1), host,
                            text_view(Version), text_view(Digest), register_queries, unregister_queries};
    return definition;
}

static int create_session(N1EI_HostV1* host, N1EI_Session** session) {
    return check(n1ei_sdk_create(host, session) == N1EI_OK && *session != NULL,
                 "Valid V1 host must create a session.");
}

static int check_queries(const TestHost* host) {
    const N1EI_QueryCallbacksV1* queries = host->queries;
    if (!queries) return check(0, "Host must receive both query callbacks.");
    void* context = queries->context;
    const N1EI_TextView absent = text_view(NULL);
    const N1EI_TextView original = text_view("Original label");
    const N1EI_TextView empty = text_view("");

    int passed = check(queries->can_capture(context, 0x29, N1EI_ROLE_PRIMARY, 0), "Accept primary DIK_GRAVE.");
    passed &= check(!queries->can_capture(context, 0x29, N1EI_ROLE_ADDITIONAL, 0), "Preserve additional-key denial.");
    passed &= check(queries->can_capture(context, 0x3B, N1EI_ROLE_PRIMARY, 0), "Accept primary F1.");
    passed &= check(equals_text(queries->display_name(context, 0x3B, N1EI_ROLE_PRIMARY,
                                                     N1EI_LANGUAGE_ENGLISH, absent), "F1"),
                    "Return the F1 extension label.");
    passed &= check(!queries->can_capture(context, 0x3B, N1EI_ROLE_ADDITIONAL, 0),
                    "Preserve F1 additional-key denial.");
    passed &= check(queries->can_capture(context, 0x3A, N1EI_ROLE_PRIMARY, 0),
                    "Accept primary Caps Lock once the host supports the event.");
    passed &= check(equals_text(queries->display_name(context, 0x3A, N1EI_ROLE_PRIMARY,
                                                     N1EI_LANGUAGE_ENGLISH, absent), "Caps Lock"),
                    "Return the Caps Lock label.");
    passed &= check(!queries->can_capture(context, 0x3A, N1EI_ROLE_ADDITIONAL, 0),
                    "Preserve Caps Lock additional-key denial.");
    passed &= check(!queries->can_capture(context, 0xE0, N1EI_ROLE_PRIMARY, 0),
                    "Preserve unnamed code denial.");
    passed &= check(!queries->can_capture(context, 0x11, N1EI_ROLE_PRIMARY, 0), "Preserve a native W denial.");
    passed &= check(queries->can_capture(context, 0x11, N1EI_ROLE_PRIMARY, 1), "Preserve a native W acceptance.");
    passed &= check(!queries->can_capture(context, 0xFF, N1EI_ROLE_PRIMARY, 0), "Preserve an unavailable code.");
    passed &= check(!queries->can_capture(context, 0x29, 999u, 0), "Preserve an unknown key role.");
    passed &= check(equals_text(queries->display_name(context, 0x29, N1EI_ROLE_PRIMARY,
                                                     N1EI_LANGUAGE_SPANISH, absent), "Acento grave"),
                    "Return the Spanish candidate label.");
    passed &= check(equals_text(queries->display_name(context, 0x29, N1EI_ROLE_PRIMARY,
                                                     N1EI_LANGUAGE_ENGLISH, absent), "Grave"),
                    "Return the English candidate label.");
    const N1EI_TextView preserved = queries->display_name(context, 0x11, N1EI_ROLE_PRIMARY, N1EI_LANGUAGE_ENGLISH, original);
    passed &= check(preserved.data == original.data && preserved.length == original.length, "Preserve original label view.");
    const N1EI_TextView unknown = queries->display_name(context, 0x29, N1EI_ROLE_PRIMARY, 999u, empty);
    passed &= check(unknown.data == empty.data && unknown.length == 0, "Preserve a present empty label for unknown language.");
    const N1EI_TextView additional = queries->display_name(context, 0x29, N1EI_ROLE_ADDITIONAL, N1EI_LANGUAGE_ENGLISH, absent);
    passed &= check(additional.data == NULL && additional.length == 0, "Preserve an absent additional-key label.");
    return passed;
}

int main(void) {
    int passed = check(n1ei_sdk_abi_version() == N1EI_SDK_ABI_VERSION, "SDK must report ABI version 1.");
    TestHost host = {0};
    N1EI_HostV1 definition = host_definition(&host);
    N1EI_Session* session = NULL;

    definition.abi_version = N1EI_SDK_ABI_VERSION + 1;
    passed &= check(n1ei_sdk_create(&definition, &session) == N1EI_UNSUPPORTED_ABI && session == NULL,
                    "Reject an unsupported host ABI.");
    definition = host_definition(&host);
    definition.struct_size = sizeof(definition) - 1;
    passed &= check(n1ei_sdk_create(&definition, &session) == N1EI_INVALID_ARGUMENT && session == NULL,
                    "Reject an incomplete host table.");
    definition = host_definition(&host);
    definition.unregister_queries = NULL;
    passed &= check(n1ei_sdk_create(&definition, &session) == N1EI_INVALID_ARGUMENT && session == NULL,
                    "Reject a missing unregistration callback.");
    definition = host_definition(&host);
    definition.sha256.data = NULL;
    passed &= check(n1ei_sdk_create(&definition, &session) == N1EI_INVALID_ARGUMENT && session == NULL,
                    "Reject a null data pointer with a nonzero identity length.");

    definition = host_definition(&host);
    if (!create_session(&definition, &session)) return 1;
    passed &= check(!n1ei_sdk_is_active(session) && !host.queries, "New session must be inactive.");
    passed &= check(n1ei_sdk_activate(session) == N1EI_ACTIVATION_REJECTED && !host.queries,
                    "Rejected host registration must leave the host unchanged.");
    host.accept_registration = 1;
    passed &= check(n1ei_sdk_activate(session) == N1EI_OK && n1ei_sdk_is_active(session), "Session must activate on retry.");
    passed &= check_queries(&host);
    passed &= check(n1ei_sdk_activate(session) == N1EI_ALREADY_ACTIVE && host.registrations == 1,
                    "Repeated activation must preserve the registration.");

    N1EI_Session* second = NULL;
    if (!create_session(&definition, &second)) {
        n1ei_sdk_destroy(session);
        return 1;
    }
    const N1EI_QueryCallbacksV1* owner = host.queries;
    passed &= check(n1ei_sdk_activate(second) == N1EI_ACTIVATION_REJECTED && host.queries == owner,
                    "A second session must not replace the active registration.");
    n1ei_sdk_destroy(second);
    passed &= check(host.queries == owner && host.unregistrations == 0, "Rejected-session destruction must preserve ownership.");

    passed &= check(n1ei_sdk_deactivate(session) == N1EI_OK && !host.queries && !n1ei_sdk_is_active(session),
                    "Deactivation must release the query pair.");
    passed &= check(n1ei_sdk_deactivate(session) == N1EI_NOT_ACTIVE, "Repeated deactivation must be harmless.");
    passed &= check(n1ei_sdk_activate(session) == N1EI_OK, "Reactivation must succeed.");
    n1ei_sdk_destroy(session);
    passed &= check(!host.queries && host.registrations == 2 && host.unregistrations == 2,
                    "Destruction must detach the session's provider.");

    definition.product_version = text_view("1.24.7.0");
    if (!create_session(&definition, &session)) return 1;
    passed &= check(n1ei_sdk_activate(session) == N1EI_ACTIVATION_REJECTED && host.registrations == 2,
                    "An incompatible game build must never register queries.");
    n1ei_sdk_destroy(session);

    TestHost identityHost = {0};
    identityHost.accept_registration = 1;
    char versionStorage[sizeof(Version)];
    char digestStorage[sizeof(Digest)];
    memcpy(versionStorage, Version, sizeof(Version));
    memcpy(digestStorage, Digest, sizeof(Digest));
    definition = host_definition(&identityHost);
    definition.product_version = text_view(versionStorage);
    definition.sha256 = text_view(digestStorage);
    if (!create_session(&definition, &session)) return 1;
    versionStorage[0] = '9';
    digestStorage[0] = '1';
    passed &= check(n1ei_sdk_activate(session) == N1EI_OK && identityHost.queries,
                    "Session must own its copy of the verified identity metadata.");
    n1ei_sdk_destroy(session);
    passed &= check(!identityHost.queries && identityHost.unregistrations == 1,
                    "Identity test session must detach on destruction.");

    passed &= check(n1ei_sdk_activate(NULL) == N1EI_INVALID_ARGUMENT &&
                    n1ei_sdk_deactivate(NULL) == N1EI_INVALID_ARGUMENT && !n1ei_sdk_is_active(NULL),
                    "Null sessions must be handled safely.");
    n1ei_sdk_destroy(NULL);

    if (passed) puts("SDK V1 C client passed ABI, query, ownership and lifecycle tests.");
    return passed ? 0 : 1;
}
