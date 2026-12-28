# Scooter Bros Rebalanced

*Repairs sold separately.*

A private story-mode mod for PengVIn on Linux. Request a damaged car as it is, or add a repair and review the full price before you pay.

## What changes

- **Scooter Bros** offers delivery alone or delivery with repairs for eligible cars. The 20% service fee applies only to the repair. Impounded vehicles require in-person pickup.
- **Garage bills** depend on the stock model value and damage tier. Upgrades do not increase the bill. Stations still sell fuel.
- **Chapter 1** keeps Joey’s first free repair under story control. His paid repairs cost half the standard quote in pocket cash. His delivery service preserves damage on a verified personal truck.
- **Premium** members can keep their membership on the save or explicitly return it for $12,500 once. The replacement app uses dollar prices.
- **Sales** use the original game rules by default. An optional setting deducts repair costs on supported shop menus, with a $250 floor and a $250 payout for verified wrecks.

## Build and test

The 0.21.11 playtest targets PengVIn ABI 1.10 and title build 1.0.2.1. It requires the native PengVIn version of VISE and the Cairo runtime. Build on Linux with Bash, a C++17-capable g++ and libCairo (`libcairo.so.2`).

```sh
./src/build.sh test
```

This builds `libscooter_bros.so` and runs the local test harness without starting the game. To build just the library, run `./src/build.sh`.

## Private playtest

Back up your existing mod folder and use a spare story save. With PengVIn and the game closed, put `mod.toml` and the built library in `mods/scooter-bros/`. Keep the folder ID `scooter-bros` for existing settings. Enable VISE and the mod in PengVIn. The unchanged 0.21.11 build still appears under its earlier display name, **Vehicle Ownership & Repair Rebalance**.

The first free visit to Joey, pickup from a real impound and physical controller input still need in-game verification. Visible crash deformation can differ after delivery.

[Controls, prices, playtest steps and recovery](docs/PLAYTEST.md) · [Third-party credits](CREDITS.md) · [VISE license](LICENSE-VISE.txt)
