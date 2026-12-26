# Novus

A suite of unofficial FFXIV tools, including a model viewer and data archive explorer. Updates on the project can be found [on my blog](https://redstrate.com/blog/series/astra-novus-status-update/).

![Screenshot of some of the applications](https://xiv.zone/novus-v3.png)

## Components

Here is an exhaustive list of tooling available here:

* Gear Editor, a graphical gear and character viewer. It also supports glTF import & export.
* Map Editor, a graphical zone viewer with basic editing capabilities.
* Excel Editor, a graphical program to view and edit Excel data sheets.
* Data Explorer, a graphical interface to explore FFXIV data archive files.
* Enemy Editor, a graphical way to view enemy models.
* Patch Diff, to see what files changed for a given patch.

## Get It

Visit [our page on xiv.zone](https://xiv.zone/software/novus/install/) for links to the Windows and Linux binaries.

## Building

Currently, the only documented way to build Novus is through `flatpak-builder`:

```shell
flatpak-builder build --user --install --install-deps-from=flathub zone.xiv.novus.yml
```

Other platforms may be supported, but you're on your own.

## Contributing & Support

Submitting patches to help fix bugs or add functionality is appreciated. Filing issues is also great, but I do this in my free time so please don't expect professional support.

Novus follows the [standard AI policy for all xiv.zone projects](https://xiv.zone/ai-policy): it is not allowed.

## License

![GPLv3](https://www.gnu.org/graphics/gplv3-127x51.png)

This project is licensed under the [GNU General Public License 3](LICENSE). Some code or assets may be licensed differently, please refer to the [REUSE](https://reuse.software/spec/) metadata.
