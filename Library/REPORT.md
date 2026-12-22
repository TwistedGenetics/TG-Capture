# Chord library report

Written by `node Library/build.cjs`. The rules below stop the build, so this file only exists for a library that passes them.

- **500 progressions**, 2397 chords, 16 genres. The 14 study sketches are not counted.
- **0 duplicates.** Two progressions count as the same if they match after ignoring key, starting chord, voicing, inversion and added colour. For example, Dm Bb F and Em9 Cmaj7 G/B are compared by how their roots and bass move and by chord family.
- **Range:** every note is from D1 to Ab4, so the default three octave passes always fit.
- **Low notes** are spaced: at least an octave above notes below F1, a fifth below A#1, a fourth below D2 and a minor third below F2.
- **Key:** on average 93% of the notes belong to the stated scale, never less than 60%. Parallel progressions are marked chromatic.
- **Average movement** between chords: 1.2 semitones per note.
- **Not done:** nobody has listened to it. Use `Library/audition.html` to hear every progression and mark any to replace.

## Genres

| Code | Genre | Count |
|---|---|---|
| AJ | Atmospheric Jungle | 40 |
| DJ | Dark Jungle | 40 |
| ID | Intelligent DnB | 30 |
| LD | Liquid DnB | 40 |
| TS | Techstep / Darkstep | 25 |
| OH | Old-school Hardcore | 25 |
| UG | UK Garage | 30 |
| SG | Speed Garage | 25 |
| DH | Deep House | 40 |
| CH | Chicago House | 20 |
| DT | Detroit Techno | 25 |
| DB | Dub Techno | 25 |
| AM | Ambient | 35 |
| JZ | Jazz / Neo Soul | 40 |
| DW | Downtempo | 25 |
| CN | Cinematic | 35 |

## Length, mood and scale

| Chords | Progressions |
|---|---|
| 2 | 5 |
| 3 | 21 |
| 4 | 169 |
| 5 | 200 |
| 6 | 89 |
| 7 | 14 |
| 8 | 2 |

| Mood | Progressions |
|---|---|
| dark | 90 |
| calm | 88 |
| driving | 75 |
| mysterious | 74 |
| warm | 72 |
| sad | 65 |
| smooth | 65 |
| hopeful | 64 |
| playful | 64 |
| soulful | 62 |
| tense | 60 |
| nostalgic | 58 |
| dreamy | 54 |
| epic | 48 |
| euphoric | 32 |
| eerie | 29 |

| Scale | Progressions |
|---|---|
| minor | 270 |
| major | 119 |
| dorian | 37 |
| phrygian | 30 |
| harmonic | 16 |
| chromatic | 13 |
| lydian | 11 |
| mixolydian | 4 |

## Near duplicates for review

These pairs are one chord apart: changing, adding or removing one chord would make them the same, over any key and starting point. The 100 listed here have six or more chords in the longer one, so they are the closest. All 949 pairs, including short progressions where sharing three of four chords is common, are in `Library/near-duplicates.csv`.

| First | Second | First chords | Second chords |
|---|---|---|---|
| DH-16 Ferry Terminal Jazz | JZ-15 Tea Before Rehearsal | Gm9 C13 Fmaj9 Bbmaj9 Em7b5 A7#9 | Fm9 Bbm9 Eb13 Abmaj7 Dbmaj7 Gm7b5 C7b9 |
| JZ-04 Sunday Shoes Off | JZ-40 Closing Time Waltz | Abmaj9 Gm7b5 C7alt Fm9 Dbmaj9 Dbm6 Eb13 | Cmaj9 Bm7b5 E7b9 Am9 Fmaj9 Fm6 Em7 |
| JZ-08 Soft Collar | JZ-15 Tea Before Rehearsal | Bbm9 Eb13 Abmaj9 Gm7b5 C7#9 Fm9 | Fm9 Bbm9 Eb13 Abmaj7 Dbmaj7 Gm7b5 C7b9 |
| LD-07 Tell Me Slowly | JZ-15 Tea Before Rehearsal | Gm9 Cm9 F13 Bbmaj9 Ebmaj9 D7#9 | Fm9 Bbm9 Eb13 Abmaj7 Dbmaj7 Gm7b5 C7b9 |
| AJ-04 Low Orbit | LD-33 Evergreen Sundown | F#m11 Dmaj9 Bm9 C#m7 Amaj7 | Dmaj9 A/C# Bm9 Gmaj9 Em9 F#m7 |
| AJ-04 Low Orbit | SG-14 Neon Forecourt | F#m11 Dmaj9 Bm9 C#m7 Amaj7 | Em7 Cmaj7 Am7 Bm7 G D |
| AJ-10 Coral Static | AM-28 Dust in a Sunbeam | Ebmaj9 Gm7 Cm9 Abmaj9 Bb9sus4 | Cadd9 Em7 Am9 Dm9 Fmaj9 G9sus4 |
| AJ-13 Undertow Hymn | CN-04 First Light on Steel | Cm9 Gm/Bb Abmaj7 Eb/G Fm9 Gm7 | Am Em/G F C/E Dm Esus4 |
| AJ-16 Shoreline Telemetry | CH-16 Brick and Mortar Jack | Fm9 Dbmaj9 Fm9 Ebadd9 Bbm9 | Bbm7 Gb Bbm7 Abadd9 Ebm7 Fm7 |
| AJ-21 Halcyon Drift | CH-08 Preacher on Track Two | Emaj9 C#m9 Amaj9 F#m9 B9sus4 | Eb Cm7 Ab Fm7 Bb7sus4 Bb7 |
| AJ-21 Halcyon Drift | CN-24 Slow Zoom Out | Emaj9 C#m9 Amaj9 F#m9 B9sus4 | D Bm7 F#m7 G Em9 Asus4 |
| AJ-22 Paper Boats | OH-20 Chipmunk Gospel | Cmaj9 G/B Am9 Em7 Fmaj9 | Ab Eb/G Fm Cm Db Eb |
| AJ-34 Tape Lagoon | AM-28 Dust in a Sunbeam | Dmaj9 Bm9 Em9 Gmaj9 Asus2 | Cadd9 Em7 Am9 Dm9 Fmaj9 G9sus4 |
| AJ-35 Pressure Front | ID-18 Modular Weather | Cm11 Dbmaj9 Cm11 Bbm9 Abmaj9 | Fm11 Gm7 Abmaj9 Gm7 Fm11 Ebmaj9 |
| AJ-36 Long Wave Radio | CN-15 Last Transmission Home | Bm9 Dmaj9 Asus2 Em9 Gmaj9 | Em9 Gadd9 Dsus4 D Am9 Cadd9 |
| AJ-38 Last Bus to the Coast | AJ-39 Moss Cathedral | Fm9 Cm7 Dbmaj9 Abmaj9 Eb9sus4 Bbm9 | Em11 Bm7 Cmaj9 G69 Am9 |
| AJ-38 Last Bus to the Coast | AM-05 Glacier Mail | Fm9 Cm7 Dbmaj9 Abmaj9 Eb9sus4 Bbm9 | Eadd9 Bsus2 F#m9 C#m7 Amaj9 |
| AM-22 Moonlit Laundry | AM-27 Slowly Then the Sea | Aadd9 F#m9 C#m7 Dmaj9 Dm6 | Gadd9 Em9 Bm7 Cmaj9 Cm6 Gadd9/D |
| AM-31 Paper Snow | DW-14 Three Day Weekend | Dbadd9 Fm7 Gbmaj9 Bbm9 Ebm9 Absus4 | Amaj7 C#m7 Dmaj7 Amaj7 Bm7 E7sus4 |
| AM-35 Stillwater | DW-14 Three Day Weekend | D69 Em9 D69 F#m7 Gmaj9 | Amaj7 C#m7 Dmaj7 Amaj7 Bm7 E7sus4 |
| DH-05 Second Floor Salon | JZ-27 Paper Fan | Gm9 Am7 Dm9 Cm9 Bbmaj9 | Abmaj7#11 Gm9 Cm9 Bbm9 Abmaj7#11 Fm9 |
| DH-14 Rainy Tuesday Keys | DH-20 Suede Shoes Shuffle | Em9 Cmaj9 F#m7b5 B7#9 Em9 A13 | Fm7 Bb9 Fm7 Dbmaj7 C7#9 |
| DH-14 Rainy Tuesday Keys | JZ-06 Half Smile | Em9 Cmaj9 F#m7b5 B7#9 Em9 A13 | Gmaj9 C#m7b5 F#7#9 Bm9 E13 |
| DH-17 Corner Booth | JZ-24 Unhurried | Bbmaj9 Gm9 Ebmaj9 Dm7 Cm9 | Amaj9 F#m9 D6 Dm6 C#m7 Bm9 |
| DJ-01 Basement Clearance | CN-13 Distant Thunder Cue | Dm Eb Gm Dm Cm Ab | Dm Ebmaj7#11 Gm Dm Cm9 Bbm |
| DJ-09 Concrete Lung | TS-14 Bone Conduction | F#m9 Fm9 Em9 F#m9 Am9 | Am9 Abm9 Gm9 Abm9 Am9 Cm9 |
| DJ-21 Crows on Pylons | DT-24 Gantry | F#m9 Gmaj7 C#m9 Em9 F#m9 Bm9 | Cm Gm Bbm Cm Fm |
| DJ-21 Crows on Pylons | DW-01 Kettle Steam | F#m9 Gmaj7 C#m9 Em9 F#m9 Bm9 | Dm9 Am9 Bbmaj9 Gm9 Am7 |
| DT-01 Assembly Line Dream | DT-05 Eight Mile Orbit | Cm7 Ebm7 Cm7 Gm7 Bbm7 | Em9 F#m9 Am9 Gm9 F#m9 C#m9 |
| DT-04 Robot Lullaby | AM-24 Sleeping Giants | Dm9 Fmaj9 C6 Gm9 Bbmaj7 Am7 | Bbm9 Dbadd9 Abadd9 Gbmaj9 Fm7 |
| DT-07 Empty Factory Ballet | CN-24 Slow Zoom Out | Gm9 Dm9 Ebmaj9 Cm9 Bbadd9 | D Bm7 F#m7 G Em9 Asus4 |
| ID-06 Civic Lights | ID-12 Cartographer | Bbmaj9 Gm9 Cm9 F13 Dm7 | Amaj9 F#m9 Bm9 E13 C#m7 F#7b9 |
| ID-15 Quiet Machine | DH-02 Terracotta Terrace | Bm9 G#m7b5 Gmaj9 F#m7 Bm9 E13 | Am9 D9 Am9 Fmaj9 Em7 |
| ID-18 Modular Weather | ID-22 Soft Reset | Fm11 Gm7 Abmaj9 Gm7 Fm11 Ebmaj9 | Abmaj9 Bbm9 Cm7 Dbmaj9 Bbm9 |
| ID-21 Fifth Column Rain | LD-16 Open Window Season | Em9 A13 Dmaj9 Gmaj9 F#m7b5 B7b9 | Bbmaj9 Ebmaj9 Dm7 G7b9 Cm9 F13 |
| ID-21 Fifth Column Rain | JZ-25 Cocoa Stand | Em9 A13 Dmaj9 Gmaj9 F#m7b5 B7b9 | Ebm9 Ab13 Dbmaj9 Gbmaj9 Bmaj9 Bb7#9 |
| ID-27 Fractal Commute | JZ-18 Crushed Mint | Fmaj9 D7#9 Gm9 C13 Am7 Abmaj7 | Dmaj9 B7#9 Em9 A13 F#m7 Fm7 |
| JZ-06 Half Smile | JZ-38 Goodnight Cloakroom | Gmaj9 C#m7b5 F#7#9 Bm9 E13 | F#m9 G#m7b5 C#7b9 F#m9 B13 Dmaj9 |
| JZ-23 Rent Party Blues | JZ-30 Sweet Talk Tax | F13 Bb9 F13 D7#9 G13 C7#9 | C9 F9 C9 A7alt Dm9 G13 |
| JZ-31 Candlewax | JZ-38 Goodnight Cloakroom | Bbm9 Cm7b5 F7alt Bbm9 Gbmaj9 | F#m9 G#m7b5 C#7b9 F#m9 B13 Dmaj9 |
| JZ-33 Good Shoes Bad Weather | CN-28 The Orphans March | Am9 Dm9 Bb13 E7#9 Am9 F9 | Em Am6 B7 Em C7 |
| LD-02 Second Wind | AM-34 Meridian | Am9 Em7/G Fmaj9 Dm9 Cmaj9 G9sus4 | Bmaj9 F#sus2 G#m9 Emaj9 C#m9 |
| LD-03 Rose Tinted Rearview | LD-39 Lantern Street | Em9 Bm7 Cmaj9 D13 Gmaj9 | Am9 Em9 Fmaj9 G13 Cmaj9 E7b9 |
| LD-04 Soft Landing | LD-07 Tell Me Slowly | Dmaj9 Gmaj9 F#m7 Bm9 Em9 A13 | Gm9 Cm9 F13 Bbmaj9 Ebmaj9 D7#9 |
| LD-04 Soft Landing | LD-14 Almost August | Dmaj9 Gmaj9 F#m7 Bm9 Em9 A13 | Emaj9 Amaj9 G#m7 C#m9 F#m9 B9sus4 |
| LD-04 Soft Landing | LD-16 Open Window Season | Dmaj9 Gmaj9 F#m7 Bm9 Em9 A13 | Bbmaj9 Ebmaj9 Dm7 G7b9 Cm9 F13 |
| LD-04 Soft Landing | DH-07 Cigar Box Rhodes | Dmaj9 Gmaj9 F#m7 Bm9 Em9 A13 | Bbm9 Ebm9 Ab13 Dbmaj9 Gbmaj9 |
| LD-04 Soft Landing | DH-29 Kitchen Light Left On | Dmaj9 Gmaj9 F#m7 Bm9 Em9 A13 | Fmaj9 Bbmaj9 Am7 Dm9 Gm9 Dbmaj9 |
| LD-04 Soft Landing | JZ-17 Left Hand Knows | Dmaj9 Gmaj9 F#m7 Bm9 Em9 A13 | Bbmaj7 Ebmaj7 Dm7 Dbdim7 Cm7 F13 |
| LD-05 Copper Sky | UG-22 Rooftop Lease | Cm9 Gm7 Fm9 Bb13 Ebmaj9 | Bm9 F#m9 Em9 A13 Dmaj9 C#7#9 |
| LD-06 Kite String | LD-33 Evergreen Sundown | Gmaj9 D/F# Em9 Cmaj9 Am9 | Dmaj9 A/C# Bm9 Gmaj9 Em9 F#m7 |
| LD-06 Kite String | CN-26 Field of Lanterns | Gmaj9 D/F# Em9 Cmaj9 Am9 | Eb Bb/D Cm7 Abadd9 Fm7 Absus2 |
| LD-07 Tell Me Slowly | DH-07 Cigar Box Rhodes | Gm9 Cm9 F13 Bbmaj9 Ebmaj9 D7#9 | Bbm9 Ebm9 Ab13 Dbmaj9 Gbmaj9 |
| LD-07 Tell Me Slowly | JZ-08 Soft Collar | Gm9 Cm9 F13 Bbmaj9 Ebmaj9 D7#9 | Bbm9 Eb13 Abmaj9 Gm7b5 C7#9 Fm9 |
| LD-09 Butterfly Weight | LD-27 Lifted | Bm9 A69 Gmaj9 D/F# Em9 F#7sus4 | Fm9 Ebadd9 Dbmaj9 Ab/C Bbm9 Eb9sus4 |
| LD-09 Butterfly Weight | LD-35 Ocean Between Us | Bm9 A69 Gmaj9 D/F# Em9 F#7sus4 | C#m9 B69 Amaj9 E/G# F#m9 |
| LD-09 Butterfly Weight | CN-04 First Light on Steel | Bm9 A69 Gmaj9 D/F# Em9 F#7sus4 | Am Em/G F C/E Dm Esus4 |
| LD-11 Morning After Rain | AM-31 Paper Snow | Cmaj9 Em7 Fmaj9 Am9 G9sus4 | Dbadd9 Fm7 Gbmaj9 Bbm9 Ebm9 Absus4 |
| LD-14 Almost August | SG-16 Sleeveless Weather | Emaj9 Amaj9 G#m7 C#m9 F#m9 B9sus4 | Ebmaj7 Ab6 Bb/D Cm7 Fm7 Bb7sus4 |
| LD-14 Almost August | DH-29 Kitchen Light Left On | Emaj9 Amaj9 G#m7 C#m9 F#m9 B9sus4 | Fmaj9 Bbmaj9 Am7 Dm9 Gm9 Dbmaj9 |
| LD-16 Open Window Season | UG-11 Side Street Serenade | Bbmaj9 Ebmaj9 Dm7 G7b9 Cm9 F13 | Fmaj9 E7#9 Am9 D9 Gm9 C13 |
| LD-16 Open Window Season | JZ-02 Second Set Table Nine | Bbmaj9 Ebmaj9 Dm7 G7b9 Cm9 F13 | Fmaj9 Bb13 Am7 D7b9 Gm9 C13 |
| LD-16 Open Window Season | JZ-17 Left Hand Knows | Bbmaj9 Ebmaj9 Dm7 G7b9 Cm9 F13 | Bbmaj7 Ebmaj7 Dm7 Dbdim7 Cm7 F13 |
| LD-16 Open Window Season | JZ-25 Cocoa Stand | Bbmaj9 Ebmaj9 Dm7 G7b9 Cm9 F13 | Ebm9 Ab13 Dbmaj9 Gbmaj9 Bmaj9 Bb7#9 |
| LD-16 Open Window Season | DW-23 Pigeon Politics | Bbmaj9 Ebmaj9 Dm7 G7b9 Cm9 F13 | F#m7 B7 Amaj7 G#m7 C#7#9 |
| LD-19 Glow in Transit | LD-27 Lifted | F#m9 Emaj9 Dmaj9 Bm9 E9sus4 | Fm9 Ebadd9 Dbmaj9 Ab/C Bbm9 Eb9sus4 |
| LD-20 Letters Unsent | DH-14 Rainy Tuesday Keys | Dm9 Bbmaj9 Em7b5 A7b9 Dm9 C13 | Em9 Cmaj9 F#m7b5 B7#9 Em9 A13 |
| LD-21 Honey Static | UG-23 Speak on It | Gmaj9 B7#9 Em9 Dm9 G13 Cmaj9 | Cm9 Bbm9 Eb13 Abmaj9 G7#9 |
| LD-22 Weightless Promise | SG-14 Neon Forecourt | Dbmaj9 Abadd9 Bbm9 Gbmaj9 Ebm9 | Em7 Cmaj7 Am7 Bm7 G D |
| LD-25 Golden Hour Bypass | DW-13 Clay Pot | Amaj9 Bm9 D/E C#m7 F#m9 Dmaj9 | Bm7 Gmaj7 D6 Em7 F#m7 |
| LD-26 Turn the Page Softly | LD-29 Somewhere Between Stops | Bbm9 Fm7 Gbmaj9 Ebm9 Ab9sus4 | Gm9 Dm7 Ebmaj9 Bbmaj9/D Cm9 F9sus4 |
| LD-26 Turn the Page Softly | CN-24 Slow Zoom Out | Bbm9 Fm7 Gbmaj9 Ebm9 Ab9sus4 | D Bm7 F#m7 G Em9 Asus4 |
| LD-27 Lifted | LD-29 Somewhere Between Stops | Fm9 Ebadd9 Dbmaj9 Ab/C Bbm9 Eb9sus4 | Gm9 Dm7 Ebmaj9 Bbmaj9/D Cm9 F9sus4 |
| LD-27 Lifted | LD-35 Ocean Between Us | Fm9 Ebadd9 Dbmaj9 Ab/C Bbm9 Eb9sus4 | C#m9 B69 Amaj9 E/G# F#m9 |
| LD-29 Somewhere Between Stops | LD-37 Small Hours Sunshine | Gm9 Dm7 Ebmaj9 Bbmaj9/D Cm9 F9sus4 | F#m9 C#m7 Dmaj9 Amaj9/C# Bm9 E13 |
| LD-33 Evergreen Sundown | SG-14 Neon Forecourt | Dmaj9 A/C# Bm9 Gmaj9 Em9 F#m7 | Em7 Cmaj7 Am7 Bm7 G D |
| LD-33 Evergreen Sundown | CN-26 Field of Lanterns | Dmaj9 A/C# Bm9 Gmaj9 Em9 F#m7 | Eb Bb/D Cm7 Abadd9 Fm7 Absus2 |
| OH-02 Field Seventeen | DW-13 Clay Pot | Cm Ab Eb Fm Gm Bb | Bm7 Gmaj7 D6 Em7 F#m7 |
| OH-05 White Glove Service | SG-14 Neon Forecourt | D A Bm G F#m | Em7 Cmaj7 Am7 Bm7 G D |
| OH-14 Muddy Trainers | OH-18 Orbital Motorway | F C Dm Am Bb C | G Em Bm C D |
| OH-14 Muddy Trainers | OH-20 Chipmunk Gospel | F C Dm Am Bb C | Ab Eb/G Fm Cm Db Eb |
| OH-16 Breakfast Set | CH-20 Last Song Before Church | A E/G# F#m D Dm | Db Ab/C Bbm7 Gb Gbm6 Ab7sus4 |
| OH-18 Orbital Motorway | OH-20 Chipmunk Gospel | G Em Bm C D | Ab Eb/G Fm Cm Db Eb |
| OH-19 Lost the Meeting Point | DW-13 Clay Pot | C#m A B E F#m G#m | Bm7 Gmaj7 D6 Em7 F#m7 |
| SG-01 Warp Nine Wardrobe | DH-35 Honeycomb Dub | Fm7 Ebm7 Fm7 Bbm7 Abm7 | Cm11 Bbm11 Gm11 Cm11 Fm11 Ebm11 |
| SG-03 Time Stretch Diva | DT-20 Vacant Lot Symphony | Gm9 Cm9 Ebmaj9 F Gm9 Dm7 | Em9 Bm9 Am9 Cmaj9 D69 |
| TS-21 Interlock | SG-21 Chrome Alloy | Bbm7 Bmaj7 Dbm7 Bmaj7 Gbmaj7 Abm7 | Dm9 Em9 Gm9 Fmaj9 Cmaj9 |
| UG-02 Gold Hoop Theory | UG-08 Slinky Offbeat | Cm9 Fm7 Gm7 Fm7 Abmaj7 | Em9 Am7 Bm7 Am7 Cmaj7 D |
| UG-02 Gold Hoop Theory | DH-11 Loose Cotton | Cm9 Fm7 Gm7 Fm7 Abmaj7 | Dm9 Em9 Dm9 Fmaj9 Em9 Am9 |
| UG-08 Slinky Offbeat | DH-11 Loose Cotton | Em9 Am7 Bm7 Am7 Cmaj7 D | Dm9 Em9 Dm9 Fmaj9 Em9 Am9 |
| UG-08 Slinky Offbeat | DT-20 Vacant Lot Symphony | Em9 Am7 Bm7 Am7 Cmaj7 D | Em9 Bm9 Am9 Cmaj9 D69 |
| UG-10 Call Waiting | DH-34 Olive Grove Loop | C#m9 F#m9 G#m7 Amaj9 B13 C#m9/G# | Bm9 C#m7 Dmaj9 E13 F#m7 |
| UG-11 Side Street Serenade | UG-18 Patent Leather | Fmaj9 E7#9 Am9 D9 Gm9 C13 | Am9 Abmaj7 Gm9 C13 Fmaj9 E7#9 |
| UG-11 Side Street Serenade | UG-23 Speak on It | Fmaj9 E7#9 Am9 D9 Gm9 C13 | Cm9 Bbm9 Eb13 Abmaj9 G7#9 |
| UG-11 Side Street Serenade | JZ-02 Second Set Table Nine | Fmaj9 E7#9 Am9 D9 Gm9 C13 | Fmaj9 Bb13 Am7 D7b9 Gm9 C13 |
| UG-18 Patent Leather | UG-23 Speak on It | Am9 Abmaj7 Gm9 C13 Fmaj9 E7#9 | Cm9 Bbm9 Eb13 Abmaj9 G7#9 |
| UG-18 Patent Leather | JZ-39 Ripe Fig | Am9 Abmaj7 Gm9 C13 Fmaj9 E7#9 | Dbmaj9 Fm7 Emaj9 Ebm9 Ab7alt |
| UG-22 Rooftop Lease | UG-23 Speak on It | Bm9 F#m9 Em9 A13 Dmaj9 C#7#9 | Cm9 Bbm9 Eb13 Abmaj9 G7#9 |
| UG-24 Night Bus Nocturne | JZ-17 Left Hand Knows | Dm9 C#dim7 Cm9 F13 Bbmaj9 | Bbmaj7 Ebmaj7 Dm7 Dbdim7 Cm7 F13 |
| UG-29 Coat Check Confession | DH-08 Ivory Coast Line | Abmaj9 Gm7 Cm9 Bbm9 Dbmaj9 | Fmaj9 Em7 Am9 Gm9 C13 Bbmaj9 |
