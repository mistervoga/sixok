# sixok

List and send Thunderbird mail from the terminal. Messages are signed with OpenPGP.

```sh
sixok                     # help
sixok mail                # newest messages
sixok mail -u             # unread only
sixok mail send           # write and send a message
sixok account             # switch account
sixok account password    # set a new password
```

## Install

```sh
sudo apt install build-essential pkg-config libgpgme-dev libxml2-dev libglib2.0-dev gnupg curl vim
make && make install    # installs to ~/.local
```

Requires Linux and Thunderbird with at least one OpenPGP key.

## Documentation

- [Guide](docs/guide.md): from the first start to encrypted mail
- [Reference](docs/reference.md): options, output, messages, limits
- [Development](docs/development.md): structure, flow, tests
- [Contributing](CONTRIBUTING.md)
- `man sixok`

## License

[Apache 2.0](LICENSE)
