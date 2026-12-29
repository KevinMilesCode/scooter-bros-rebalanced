# Test record

Version 0.23.3 adds condition markers to the Scooter Bros vehicle list. The markers use registration data and recent damage readings. They don’t change quotes, payments or delivery eligibility.

## Current package

Run `./scooter-bros/src/build.sh test` from the repository root to compile the library and run the simulated PengVIn host. The tests use simulated inventory, input, money and save events. No game files or user saves are required.

- **Phone** covers a 36-car list, the group separator, duplicates, input in both directions, blocked delivery, switching services and matching the submitted amount to the displayed selection.
- **Condition markers** cover all six conditions, a missing vehicle, conflicting readings and a changed registration. The simulated phone checks the rendered marker as the selection moves between two identical models in a 36-car list.
- **Rename** covers two word fields, redraws, malformed or missing labels, returning to the Rename action and rejecting the wrong registration. All 119 candidate label hashes were found in the local English text bank. The mapping to the live vehicle record still needs verification.
- **Joey** keeps the same shop and $26,000 vehicle value while the simulated chapter changes. Moderate damage goes from $325 in cash to $650 with BuckMe available. Minor damage after Chapter 1 costs $195.
- **Payments** cover a changed vehicle or amount, insufficient funds, canceling, a split payment, a failed repair and a single Premium refund. The disabled sales option leaves sale handling with the game.
- **Packaging** covers compilation, export and dependency checks, discovery, settings persistence and a rebuild from the extracted workshop ZIP. A separate test passed the Linux tarball through the PengVIn installer in a temporary folder. It rejected a corrupted copy, resolved VISE first, left the mod disabled on installation and passed enable, disable and upgrade checks. Download from a live release is a separate check.

The [list](images/vehicles.png), [total loss](images/condition.png), [delivery](images/delivery-only.png), [repair](images/delivery-repair.png) and [refund](images/premium.png) previews use the mod’s own 512 × 1024 phone renderer with sample records. The vehicle photo comes from the installed game. These previews show the layout at full resolution. They do not establish how the phone behaves in a running session.

## In-game observations on separate story saves

| Version | What happened |
| --- | --- |
| 0.22.1 | [Xero Gas](images/fuel-only.png) showed **Garage required** with no repair price. Confirming the disabled row charged nothing. Refueling cost $28 and filled the tank from 23 to 50. |
| 0.22.0 | Stockyard offered the Bourbon Windsor for [the original $9,500](images/windsor-original.png) or [the standard $31,650](images/windsor-standard.png). Canceling preserved the balance. Buying charged $31,650 once and the registration persisted after reload. The 67 supported fees are catalog matches, not 67 completed purchases. |
| 0.21.11 | Joey charged $325 in pocket cash for moderate Ganado damage. The unmodified game charged $100 for comparable damage in a separate run. |
| 0.21.10 | [Joey’s minor repair](images/joey.png) took $98 from pocket cash. On a separate save a Granger delivery with repair charged $868 once, including $2 for distance. The rear plate remained visible. |
| 0.21.9 | At [Pay ’n’ Spray](images/garage-payment.png), canceling left the balance alone. Confirming later took $975 once from BuckMe. The inputs came from a virtual controller. Returning Premium with no daily credits left paid $12,500 once. The membership stayed cleared after reload. |

## What to check in game

Use a separate manual save. Take note of the vehicle, plate, engine condition, BuckMe and pocket cash before each comparison.

1. **Phone.** Scroll past five cars and through both groups using a physical controller. Check the photo, owner, bag and focus. Compare a clean car, a damaged car and one with unknown condition. Check the written condition against the marker and verify it stays with the same car as you scroll. Choose a nickname in both word slots. Confirm, cancel another change, reload, then reset. Compare two registrations of the same model.
2. **Pricing.** For a moderately damaged Granger with $1 distance, verify $101 and $867 on one screen. Switch services twice. Back out without a charge. Order once and compare the balance, damage and visible plate after arrival.
3. **Premium.** On a member save, Back must leave membership and funds alone. On a disposable copy only, confirm the return, verify one $12,500 deposit, save and reload. Nonmembers should see their vehicle list.
4. **Story and impound.** Check the first free tutorial repair at Joey’s before a paid visit. Confirm an actual impound blocks delivery until in-person pickup. Switch off **Scooter Bros replacement** for any mission requiring the original app.
5. **General mod shops.** Visit a vehicle customization shop outside the Pay ’n’ Spray chain, Joey’s garage and the two dialogue-sale shops. First record which services it offers with the mod off, using a clean car and a damaged one. If it offers repairs, repeat with the mod on. Compare the quote, cancel without paying, then confirm once and verify the actual debit and repair. Check upgrades and resprays still work. Compare any registration and menu-based sale options separately. Repeat for each distinct menu layout.
6. **Recovery.** If an amount changes unexpectedly, a plate disappears or a payment is unconfirmed, stop and return to the earlier save. Do not submit the same payment again.

[Player guide](../scooter-bros/README.md) · [Back to the overview](../README.md)

Game imagery in the previews and captures comes from Grand Theft Auto VI by Rockstar Games. The images document gameplay and the mod’s interface. The installable package reads vehicle portraits from the player’s game and contains no screenshots.
