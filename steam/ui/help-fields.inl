extern "C" {
    extern char* helpCursor;
    extern char errorZero[], errorOther[], defaultMessage[];
}

// A null input continues after the last separator, including empty fields.
extern "C" char* nextHelpTextField(char* input)
{
    if (input) helpCursor = input;
    else if (helpCursor) ++helpCursor;
    else return nullptr;

    char* field = helpCursor;
    while (*helpCursor && *helpCursor != '|') ++helpCursor;
    if (*helpCursor) *helpCursor = 0;
    else helpCursor = nullptr;
    return field;
}

struct ErrorCatalog {
    char* describe(int);
    char* fallback(int);
};

char* ErrorCatalog::describe(int code)
{
    return code ? errorOther : errorZero;
}

char* ErrorCatalog::fallback(int)
{
    return defaultMessage;
}
