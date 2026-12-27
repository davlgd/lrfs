/* For the refusals: a name that no file defines. */
int missing(void);
int main(void) { return missing() + missing(); }
