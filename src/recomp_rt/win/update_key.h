/* The public key of the update files (game updates spec, Q658 and Q669).
 *
 * Every game from 0.8.4 trusts this key: it checks the signature of update.json and of appcast.xml on the project
 * site with it (src/recomp_rt/win/update_sig.c), and the Mac app gives it to Sparkle as SUPublicEDKey. The private
 * key stays in the keychain of Max's Mac, as the item that Sparkle's generate_keys makes for the account
 * UPDATE_KEY_ACCOUNT. It is never in a file of any repo.
 *
 * Changing this key is a one-way door: a game that has the old key refuses every file signed with the new one, so
 * its players must download the next release by hand. Only tools/release/set_update_key.sh writes this line. It
 * checks that the key is the public key of the keychain item first.
 *
 * Max made the key pair on 9 December 2026 with Sparkle 2.10.1's generate_keys. set_update_key.sh checked that the
 * keychain item has this public key and that its signature passes the game's check. */
#ifndef UPDATE_KEY_H
#define UPDATE_KEY_H

#define UPDATE_KEY_ACCOUNT "cm0102-bosman-edition"
#define UPDATE_PUBLIC_KEY_B64 "a9JlCAssUS8S2QDr6+ewVbAuSmeLaI1ctUfD0JSDf2Y="

#endif
