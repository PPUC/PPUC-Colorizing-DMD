# Signing

The editor signs the `.cROMc` it exports with your signing key. libserum checks the signature
when it loads the file, without going online:

- **Signed**: the file is the one you released. libserum's log names you.
- **Not signed**: nothing is shown; libserum's log says that the file is not signed, and the
  file takes 30 seconds longer to load on a machine (not in the editor).
- **Modified**: someone changed the file after you signed it. libserum still loads and plays it,
  but shows the **signing notice** on the DMD for the first 10 seconds and then for 5 seconds
  every 5 to 10 minutes.

Signing protects nothing: anyone can still change a `.cROMc`. It tells players whether a file
is still yours.

## Your signing key

`Settings -> Signing` holds your key. It stays on this computer, in the editor's settings.

1. `Make a Signing Key` makes the key. The page shows its `Public key`; `Copy` copies it.
2. `Request Certificate` asks for a certificate that says the key is yours. The editor signs in
   to GitHub if it is not yet (as for team projects) and opens a request in
   [PPUC/colorization-signing](https://github.com/PPUC/colorization-signing) as your account;
   the certificate is issued for that account. The page links the request.
3. A trusted member of PPUC approves it, usually within a day. `Check for the Certificate`
   then takes the certificate in; the page also checks by itself when you open it again. A
   refused request says why, and `Request Certificate` can be used again.
4. The page says `Exports are signed as ...` with your name once libserum accepts the
   certificate, or why it cannot be used.

A certificate you got another way (from a trusted member, if GitHub cannot be used) goes into
`Certificate` by hand.

Until the certificate is there the editor exports unsigned files, and the status bar says so
after an export. `Make a New Key...` replaces the key; you need a new certificate for it, and
a request for the old key is no longer awaited. Files
you signed with the old key stay signed.

## Your key on another computer

To sign as the same author on a second computer (a desktop by day and a laptop in the evening),
take the key there instead of making another one:

1. On the computer with the key, `Settings -> Signing -> Export...` asks for a passphrase twice
   (at least 8 characters) and saves the key and its certificate in a `.cdmdsigning` file. The
   key in the file is encrypted with the passphrase; nobody can recover a forgotten one.
2. Take the file to the other computer, for example on a USB stick.
3. There, `Settings -> Signing -> Import...` asks for the file and the passphrase; it replaces
   a key the computer had (after asking). `OK` keeps it, as for every setting.
4. Delete the file, or keep it somewhere safe as a backup. With the file and the passphrase
   anyone signs as you.

The import refuses a wrong passphrase, a file that was changed or damaged after the export (it
cannot tell these apart), and a file of a newer editor. Both computers then sign with the same
key; a certificate request one of them made is not carried over.

## Signing a project's export

Every project is signed by default. `File -> Project Settings...` -> `Sign the exported .cROMc`
turns it off for one project; the project file keeps the choice, and a team project shares it.
After an export the status bar says whether the file was signed.

A project whose license is fixed for a plugin (see "A fixed license" in
[Project Files](01-project-files.md)) is always signed: the choice is locked, and the export
stops when this computer has no signing key with a certificate. `Open Settings...` then leads to
`Settings -> Signing`.

## The signing notice

The signing notice is a frame of the project that libserum shows instead of the game's frames
while the notice is up. Write whatever message you like on it: who made the colorization, where
the original is.

- `Edit -> Edit Signing Notice` goes to it, and makes it first when the project has none. The
  first signed export makes it as well. A new notice is black with the words
  `COLORIZATION MODIFIED` in white, on HD too.
- It is the last frame of the frame list, captioned `Signing notice`. Frames you add or move
  behind the last frame go before it, and it does not move.
- It is a frame like any other: HD, color rotations, dynamic content, sprites, a background or
  a background scene (the scene its trigger starts) all show. libserum never identifies it from
  a ROM frame, and its PUP and monochrome triggers are not exported.
- When the notice ends, the game's frames show again as if the notice had not been there.
- Deleting it is allowed. libserum then writes `COLORIZATION MODIFIED` over the game's frames
  instead, which it also does when someone removes the notice from the file.

## Testing what players see

`File -> Export Modified .cROMc for Testing...` exports the project as usual, signed with your
key if you have one, and then changes a byte of the signature. libserum takes the file for a
modified one and shows the notice. Without a key the file gets a signature block that no key
made, with the same result. Do not release such a file.
