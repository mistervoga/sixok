/* Find the default Thunderbird profile. */
#ifndef SIXOK_ACCOUNT_PROFILE_H
#define SIXOK_ACCOUNT_PROFILE_H

/* Finds the default profile, including Snap and Flatpak (caller frees). */
char *find_profile(const char *home);

#endif
