"""Rule option "Hide private bids" (0.8.0 slice 6, src/recomp_rt/win/private_bids.c): the under-offer mark.

TRANSFER_MANAGER::is_player_under_offer 0x8cde70, the human's view, walks the player's offers (the offer in esi). For a
private offer that is neither from the human's club nor for its player, it gives 1 when the human has the player on the
shortlist (ebp, 0x8ce050). With the option on, the private bid of a computer club does not count and the loop goes on
with the next offer (0x8ce054)."""

INSNS = {
    0x8CE052: ("jne 0x8ce09d", "if (!cc_e(F) && !rt_private_bid_hidden(esi)) goto L_8ce09d;"),
}
