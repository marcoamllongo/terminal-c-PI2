from pathlib import Path
import os
import random
import re
import subprocess
import sys
import tempfile
import unittest

EXE = Path(sys.argv.pop(1) if len(sys.argv) > 1 and not sys.argv[1].startswith("-")
           else ("terminal.exe" if os.name == "nt" else "terminal")).resolve()

KEY = bytes(range(32)).hex()
NONCE = "000000000000004a00000000"
BASE = f"{KEY} {NONCE}"

PLAIN = ("Ladies and Gentlemen of the class of '99: If I could offer you "
         "only one tip for the future, sunscreen would be it.")

CIPHER = ("6e2e359a2568f98041ba0728dd0d6981"
          "e97e7aec1d4360c20a27afccfd9fae0b"
          "f91b65c5524733ab8f593dabcd62b357"
          "1639d624e65152ab8f530c359f0861d8"
          "07ca0dbf500d6a6156a38e088a22b65e"
          "52bc514d16ccf806818ce91ab7793736"
          "5af90bbf74a35be6b40b8eedf2785e42"
          "874d")


class TerminalTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)

    def run_terminal(self, commands, sair=True, autenticar=True):
        if autenticar and not (self.root / "usuarios.txt").exists():
            cadastro = self.run_terminal(
                "registrar teste_auto\nsenha123\nsenha123",
                autenticar=False
            )
            self.assertIn("Usuario salvo", cadastro)

        if isinstance(commands, str):
            commands = commands.encode("utf-8")

        if autenticar:
            commands = b"login teste_auto\nsenha123\n" + commands

        if sair:
            commands += b"\nsair\n"

        result = subprocess.run(
            [str(EXE)],
            input=commands,
            cwd=self.root,
            capture_output=True,
            timeout=60
        )

        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertNotIn(b"AddressSanitizer", result.stderr)
        self.assertNotIn(b"runtime error:", result.stderr)

        out = (result.stdout + result.stderr).decode(
            "utf-8", errors="replace"
        ).replace("\r\n", "\n")

        if autenticar:
            marcador = "Login realizado. Bem-vindo, teste_auto!\n"
            self.assertIn(marcador, out, "Falha na autenticacao da fixture")
            out = out.split(marcador, 1)[1]

        return out

    def expect(self, command, message, autenticar=True):
        self.assertIn(
            message,
            self.run_terminal(command, autenticar=autenticar),
            command
        )

    def test_01_help_all(self):
        out = self.run_terminal("ajuda", autenticar=False)

        for cmd in ("ajuda", "sair", "ec", "criar", "cat", "cesar", "chacha20",
                    "registrar", "login", "logout", "quem-sou"):
            with self.subTest(cmd=cmd):
                self.assertRegex(out, r"(?m)^  " + re.escape(cmd) + r"\s")
                self.expect("ajuda " + cmd, "Sintaxe:", autenticar=False)

    def test_02_dispatch(self):
        self.expect("\n  \tec teste", "terminal> teste\n")
        self.expect("inexistente", "comando desconhecido")
        self.expect("ec", "falta informar")
        self.expect("sair agora\nec ainda-aqui", "terminal> ainda-aqui\n")
        self.expect("ajuda desconhecido", "comando desconhecido")
        self.expect("ajuda cesar extra", "informe somente um comando")

    def test_03_input_boundary(self):
        self.expect("ec " + "A" * 1020, "A" * 1020 + "\n")

        out = self.run_terminal("ec " + "A" * 1021 + "\nec seguinte")

        self.assertIn("comando muito longo", out)
        self.assertIn("terminal> seguinte\n", out)
        self.assertNotIn("A" * 1020, out)

    def test_04_input_null(self):
        out = self.run_terminal(b"ec antes\x00depois\nec seguinte")

        self.assertIn("caractere nulo", out)
        self.assertIn("terminal> seguinte\n", out)
        self.assertNotIn("terminal> antes", out)

    def test_05_crlf_and_eof(self):
        self.expect(b"ec CRLF\r\n", "terminal> CRLF\n")

        out = self.run_terminal(
            b"ec " + b"A" * 1020 + b"\r\n",
            sair=False
        )

        self.assertIn("A" * 1020 + "\n", out)
        self.assertIn(
            "terminal> ultimo\n",
            self.run_terminal("ec ultimo", sair=False)
        )
        self.assertIn(
            "comando muito longo",
            self.run_terminal("ec " + "A" * 2000, sair=False)
        )

    def test_06_file_create_read_no_overwrite(self):
        self.expect("criar mensagem.txt original", "Arquivo criado com sucesso")
        self.expect("cat mensagem.txt", "original")
        self.expect("criar mensagem.txt alterado", "Erro ao criar arquivo")

        self.assertEqual(
            (self.root / "mensagem.txt").read_bytes(),
            b"original"
        )

        self.expect("criar vazio.txt", "Texto ausente")
        self.expect("cat inexistente.txt", "Arquivo nao encontrado")

    def test_07_file_names(self):
        invalid = ("../fora.txt", "/absoluto", "C:\\Windows", "usuarios.txt",
                   "USUARIOS.TXT", ".gitignore", "CON.txt", "NUL", "COM1.log",
                   "a" * 100, "arquivo.", "arquivo:stream")

        for name in invalid:
            with self.subTest(name=name):
                self.expect(f"criar {name} dados", "Nome do arquivo invalido")
                self.expect(f"cat {name}", "Nome do arquivo invalido")
                self.expect(f"cesar cifrar -f {name} 3", "nome de arquivo invalido")
                self.expect(f"chacha20 cifrar -f {BASE} {name}", "Erro:")

        self.expect("cat arquivo.txt extra", "Nome do arquivo invalido")

        self.assertEqual(
            {p.name for p in self.root.iterdir()},
            {"usuarios.txt"}
        )

        name = "a" * 99
        self.expect(f"criar {name} ok", "Arquivo criado")
        self.expect(f"cat {name}", "ok")

    def test_08_cat_binary_controls(self):
        (self.root / "controle.txt").write_bytes(
            b"A\x00B\r\nC\x1b[31mD\x1aE\x7fF\n"
        )

        out = self.run_terminal("cat controle.txt")

        self.assertIn("A\\x00B\nC\\x1b[31mD\\x1aE\\x7fF", out)
        self.assertNotIn("\x1b", out)

    def test_09_cesar_all_shifts(self):
        text = "ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz 123!?"

        for shift in range(26):
            with self.subTest(shift=shift):
                expected = "".join(
                    chr((ord(c)-ord("A")+shift) % 26+ord("A"))
                    if "A" <= c <= "Z" else
                    chr((ord(c)-ord("a")+shift) % 26+ord("a"))
                    if "a" <= c <= "z" else c for c in text
                )

                self.expect(
                    f'cesar cifrar -t "{text}" {shift}',
                    "terminal> " + expected + "\n"
                )

                self.expect(
                    f'cesar decifrar -t "{expected}" {shift}',
                    "terminal> " + text + "\n"
                )

    def test_10_cesar_invalid_and_boundary(self):
        for args in ("", "cifrar", "cifrar -x ABC 3", "cifrar -tABC 3",
                     "cifrar -t ABC -1", "cifrar -t ABC 26",
                     "cifrar -t ABC 999999999999999999999",
                     "cifrar -t ABC 3 extra", 'cifrar -t "" 3',
                     'cifrar -t "ABC 3', "cifrar -t " + "A"*497 + " 3 EXTRA"):
            with self.subTest(args=args[:50]):
                self.expect("cesar " + args, "Erro:")

        self.expect("cesar cifrar -t " + "A"*497 + " 3", "D"*497 + "\n")
        self.expect("cesar cifrar -t ABC\t3", "terminal> DEF\n")
        self.expect('cesar cifrar -t "ABC XYZ" 3', "terminal> DEF ABC\n")

    def test_11_cesar_binary_no_overwrite(self):
        original = bytes(range(256))*5 + b"ABC\x00XYZ\r\n"
        path = self.root / "dados.bin"
        path.write_bytes(original)

        self.expect("cesar cifrar -f dados.bin 3", "Arquivo gerado")

        output = self.root / "dados.bin.cifrado"

        self.assertEqual(len(output.read_bytes()), len(original))

        cipher = output.read_bytes()

        self.expect("cesar cifrar -f dados.bin 5", "ja existe")
        self.assertEqual(output.read_bytes(), cipher)

        self.expect("cesar decifrar -f dados.bin.cifrado 3", "Arquivo gerado")

        self.assertEqual(
            (self.root / "dados.bin.cifrado.decifrado").read_bytes(),
            original
        )
        self.assertEqual(path.read_bytes(), original)

    def test_12_cesar_empty_and_existing(self):
        (self.root / "empty.bin").touch()

        self.expect("cesar cifrar -f empty.bin 0", "Arquivo gerado")
        self.assertEqual((self.root / "empty.bin.cifrado").read_bytes(), b"")

        self.expect("cesar cifrar -f ausente.bin 3", "arquivo nao encontrado")

        (self.root / "existing.txt").write_bytes(b"ABC")
        (self.root / "existing.txt.cifrado").write_bytes(b"KEEP")

        self.expect("cesar cifrar -f existing.txt 3", "ja existe")
        self.assertEqual(
            (self.root / "existing.txt.cifrado").read_bytes(),
            b"KEEP"
        )

    def test_13_shared_name_limits(self):
        for alg in ("cesar", "chacha20"):
            def command(action, name):
                return (f"cesar {action} -f {name} 3" if alg == "cesar"
                        else f"chacha20 {action} -f {BASE} {name}")

            prefix = "a" if alg == "cesar" else "b"
            name = prefix * 81

            (self.root / name).write_bytes(b"ABC")

            self.expect(command("cifrar", name), "Arquivo gerado")
            self.expect(command("decifrar", name + ".cifrado"), "Arquivo gerado")

            self.assertEqual(
                (self.root / (name + ".cifrado.decifrado")).read_bytes(),
                b"ABC"
            )

            self.expect("cat " + name + ".cifrado.decifrado", "ABC")

            for size, action in ((82, "cifrar"), (90, "decifrar")):
                name = prefix * size
                (self.root / name).write_bytes(b"ABC")

                self.expect(command(action, name), "longo demais")

                suffix = ".cifrado" if action == "cifrar" else ".decifrado"
                self.assertFalse((self.root / (name + suffix)).exists())

    def test_14_chacha_rfc8439(self):
        self.expect(f"chacha20 cifrar -t {BASE} {PLAIN}", CIPHER)
        self.expect(f"chacha20 decifrar -t {BASE} {CIPHER}", PLAIN)

    def test_15_chacha_text_limit(self):
        out = self.run_terminal(f"chacha20 cifrar -t {BASE} " + "x"*400)

        cipher = re.search(r"(?m)^[0-9a-f]{800}$", out)

        self.assertIsNotNone(cipher, out)
        self.expect(f"chacha20 decifrar -t {BASE} {cipher.group()}", "x"*400)
        self.expect(f"chacha20 cifrar -t {BASE} " + "x"*401, "de 1 a 400")
        self.expect(f"chacha20 decifrar -t {BASE} " + "00"*401, "hexadecimal valido")

    def test_16_chacha_invalid(self):
        for args in ("", "cifrar", f"cifrar -x {BASE} abc",
                     f"cifrar -t {KEY[:-1]} {NONCE} abc",
                     f"cifrar -t {KEY}0 {NONCE} abc",
                     f"cifrar -t g{KEY[1:]} {NONCE} abc",
                     f"cifrar -t {KEY} {NONCE[:-1]} abc",
                     f"cifrar -t {KEY} {NONCE}0 abc",
                     f"cifrar -t {KEY} g{NONCE[1:]} abc",
                     f"cifrar -t {BASE}", f"decifrar -t {BASE} abc",
                     f"decifrar -t {BASE} gg", f"cifrar -f {BASE} foo bar"):
            with self.subTest(args=args):
                self.expect("chacha20 " + args, "Erro:")

    def test_17_chacha_binary_blocks(self):
        for size in (0, 1, 63, 64, 65, 114, 1025):
            with self.subTest(size=size):
                name = f"bloco{size}.bin"
                original = bytes(i % 256 for i in range(size))
                (self.root / name).write_bytes(original)

                base = f"{KEY} {size+1:024x}"

                self.expect(f"chacha20 cifrar -f {base} {name}", "Arquivo gerado")

                output = self.root / (name + ".cifrado")
                before = output.read_bytes()

                self.expect(f"chacha20 cifrar -f {base} {name}", "ja existe")
                self.assertEqual(output.read_bytes(), before)

                self.expect(
                    f"chacha20 decifrar -f {base} {name}.cifrado",
                    "Arquivo gerado"
                )

                self.assertEqual(
                    (self.root / (name + ".cifrado.decifrado")).read_bytes(),
                    original
                )

    def test_18_chacha_10mib(self):
        size = 10 * 1024 * 1024
        data = bytes(range(256)) * (size // 256)

        (self.root / "max.bin").write_bytes(data)

        self.expect(f"chacha20 cifrar -f {BASE} max.bin", "Arquivo gerado")
        self.expect(f"chacha20 decifrar -f {BASE} max.bin.cifrado", "Arquivo gerado")

        self.assertEqual(
            (self.root / "max.bin.cifrado.decifrado").read_bytes(),
            data
        )

        (self.root / "grande.bin").write_bytes(data + b"A")

        self.expect(
            f"chacha20 cifrar -f {KEY} {'01'*12} grande.bin",
            "maior que 10 MiB"
        )
        self.assertFalse((self.root / "grande.bin.cifrado").exists())

    def test_19_chacha_escaped_output(self):
        out = self.run_terminal(
            f"chacha20 cifrar -t {BASE} " + chr(27) + "[31m"
        )

        cipher = re.search(r"(?m)^[0-9a-f]{10}$", out)

        self.assertIsNotNone(cipher, out)

        out = self.run_terminal(f"chacha20 decifrar -t {BASE} {cipher.group()}")

        self.assertNotIn(chr(27), out)
        self.assertIn("\\x1b[31m", out)

    def test_20_auth_session_and_persistence(self):
        self.expect("quem-sou", "Nenhum usuario logado", autenticar=False)
        self.expect("logout", "nenhum usuario logado", autenticar=False)
        self.expect(
            "login demo\nteste123",
            "usuario ou senha incorretos",
            autenticar=False
        )
        self.expect(
            "registrar demo\nteste123\nteste123",
            "Usuario salvo com sucesso",
            autenticar=False
        )

        database = self.root / "usuarios.txt"
        before = database.read_bytes()

        self.assertNotIn(b"teste123", before)
        self.assertRegex(before, rb"^demo;[0-9a-f]{16}\r?\n$")

        self.expect(
            "registrar demo\noutra123\noutra123",
            "ja cadastrado",
            autenticar=False
        )

        self.assertEqual(database.read_bytes(), before)

        self.expect(
            "login demo\nerrada",
            "usuario ou senha incorretos",
            autenticar=False
        )

        out = self.run_terminal(
            "login demo\nteste123\nquem-sou\nlogin demo\n"
            "logout arg\nquem-sou extra\nlogout\nquem-sou",
            autenticar=False
        )

        for s in ("Login realizado", "terminal> demo\n", "sessao ativa",
                  "'logout' nao aceita", "'quem-sou' nao aceita",
                  "Ate logo, demo", "Nenhum usuario logado"):
            self.assertIn(s, out)

        self.expect("login demo\nteste123", "Login realizado", autenticar=False)

    def test_21_auth_invalid_and_limits(self):
        for command in ("registrar", "registrar ab", "registrar " + "a"*31,
                        "registrar a;b", "registrar demo abc123",
                        "registrar demo\nabc", "registrar demo\n" + "a"*65,
                        "registrar demo\nabc;d", "registrar demo\nabc d",
                        "registrar demo\nabc\x1bdef"):
            with self.subTest(command=command[:50]):
                self.expect(command, "Erro:", autenticar=False)

        self.assertFalse((self.root / "usuarios.txt").exists())

        self.expect("registrar abc\nabcd\nabcd", "Usuario salvo", autenticar=False)

        self.expect(
            "registrar " + "u"*30 + "\n" + "p"*64 + "\n" + "p"*64,
            "Usuario salvo",
            autenticar=False
        )

        self.expect(
            "login " + "u"*30 + "\n" + "p"*64,
            "Login realizado",
            autenticar=False
        )

    def test_22_corrupt_credentials(self):
        db = self.root / "usuarios.txt"

        for bad in (b"linha_sem_quebra", b"demo;bad\n", b"demo;0123456789abcdef",
                    b"abc;0123456789abcdef\x00\n", b"A"*500 + b"\n",
                    b"demo;0123456789abcdef\ndemo;0123456789abcdef\n"):
            with self.subTest(bad=bad[:40]):
                db.write_bytes(bad)

                self.expect(
                    "registrar demo\nteste123\nteste123",
                    "Erro ao consultar usuarios",
                    autenticar=False
                )

                self.expect(
                    "login demo\nteste123",
                    "Erro ao consultar usuarios",
                    autenticar=False
                )

                self.assertEqual(db.read_bytes(), bad)

    def test_23_credentials_crlf(self):
        self.expect(
            "registrar demo\nteste123\nteste123",
            "Usuario salvo",
            autenticar=False
        )

        db = self.root / "usuarios.txt"

        db.write_bytes(
            db.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n")
        )

        self.expect("login demo\nteste123", "Login realizado", autenticar=False)
        self.expect("registrar outro\nteste123\nteste123", "Usuario salvo", autenticar=False)
        self.expect("login outro\nteste123", "Login realizado", autenticar=False)

    def test_24_credentials_io_failure(self):
        (self.root / "usuarios.txt").mkdir()

        self.expect(
            "registrar demo\nteste123\nteste123",
            "Erro ao consultar usuarios",
            autenticar=False
        )

        self.expect(
            "login demo\nteste123",
            "Erro ao consultar usuarios",
            autenticar=False
        )

    def test_25_read_failure_cleanup(self):
        (self.root / "diretorio").mkdir()

        for command in ("cesar cifrar -f diretorio 3",
                        f"chacha20 cifrar -f {BASE} diretorio"):
            self.expect(command, "Erro:")
            self.assertFalse((self.root / "diretorio.cifrado").exists())

    def test_26_randomized_inputs(self):
        rng = random.Random(42)
        cmds = []

        for _ in range(600):
            cmd = rng.choice(("cesar", "chacha20", "criar", "cat", "ajuda"))

            args = "".join(
                rng.choice("az09? !_-;\t")
                for _ in range(rng.randrange(1, 1200))
            )

            cmds.append(cmd + " " + args)

        out = self.run_terminal("\n".join(cmds) + "\nec sobreviveu")

        self.assertIn("terminal> sobreviveu\n", out)

    def test_27_password_confirmation(self):
        out = self.run_terminal(
            "registrar demo\nteste123\noutra123",
            autenticar=False
        )

        self.assertIn("Confirme a senha:", out)
        self.assertIn("senhas diferentes", out)
        self.assertFalse((self.root / "usuarios.txt").exists())

        out = self.run_terminal(
            "registrar demo\nteste123",
            sair=False,
            autenticar=False
        )

        self.assertIn("senha invalida", out)
        self.assertFalse((self.root / "usuarios.txt").exists())

        self.expect(
            b"registrar demo\ntes\x00te123",
            "senha invalida",
            autenticar=False
        )

        self.assertFalse((self.root / "usuarios.txt").exists())

        self.expect(
            "registrar demo\nteste123\nteste123",
            "Usuario salvo",
            autenticar=False
        )

        self.expect("login demo teste123", "Erro:", autenticar=False)
        self.expect("login demo\nteste123", "Login realizado", autenticar=False)

    def test_28_quoted_echo(self):
        self.expect('ec "ola mundo"', "terminal> ola mundo\n")
        self.expect('ec ""', "falta informar")

    def test_29_cipher_quote_boundaries(self):
        self.expect("cesar cifrar -t " + "A"*498 + " 3", "1 a 497")
        self.expect('cesar cifrar -t " A B " 3', "terminal>  D E \n")
        self.expect('cesar cifrar -t ABC" 3', "aspas invalidas")
        self.expect(f'chacha20 cifrar -t {BASE} "ABC', "aspas invalidas")
        self.expect(f'chacha20 cifrar -t {BASE} ""', "1 a 400")
        self.expect(f'chacha20 decifrar -t {BASE} "00', "aspas invalidas")

    def test_30_cesar_file_limit(self):
        size = 10 * 1024 * 1024
        original = bytes(range(256)) * (size // 256)

        (self.root / "limite.bin").write_bytes(original)

        self.expect("cesar cifrar -f limite.bin 25", "Arquivo gerado")
        self.expect("cesar decifrar -f limite.bin.cifrado 25", "Arquivo gerado")

        self.assertEqual(
            (self.root / "limite.bin.cifrado.decifrado").read_bytes(),
            original
        )

        (self.root / "excesso.bin").write_bytes(original + b"A")

        self.expect("cesar cifrar -f excesso.bin 25", "maior que 10 MiB")
        self.assertFalse((self.root / "excesso.bin.cifrado").exists())

    def test_31_autorizacao_sem_login(self):
        (self.root / "dados.txt").write_bytes(b"CONTEUDO_PRIVADO")

        comandos = (
            "ec MARCADOR_PRIVADO",
            "criar proibido.txt dados",
            "cat dados.txt",
            "cesar cifrar -t ABC 3",
            f"chacha20 cifrar -t {BASE} ola"
        )

        out = self.run_terminal("\n".join(comandos), autenticar=False)

        self.assertEqual(out.count("sessao autenticada necessaria"), len(comandos))
        self.assertNotIn("MARCADOR_PRIVADO", out)
        self.assertNotIn("CONTEUDO_PRIVADO", out)
        self.assertNotIn("terminal> DEF\n", out)
        self.assertFalse((self.root / "proibido.txt").exists())

    def test_32_autorizacao_login_logout(self):
        out = self.run_terminal(
            "registrar demo\nsenha123\nsenha123\n"
            "login demo\nsenha123\nquem-sou\n"
            "criar permitido.txt dados\ncat permitido.txt\n"
            "logout\ncriar bloqueado.txt dados\ncat permitido.txt",
            autenticar=False
        )

        self.assertIn("Login realizado", out)
        self.assertIn("terminal> demo\n", out)
        self.assertIn("Arquivo criado", out)
        self.assertIn("terminal> dados\n", out)
        self.assertEqual(out.count("sessao autenticada necessaria"), 2)

        self.assertEqual(
            (self.root / "permitido.txt").read_bytes(),
            b"dados"
        )
        self.assertFalse((self.root / "bloqueado.txt").exists())

    def test_33_autorizacao_senha_errada(self):
        out = self.run_terminal(
            "registrar demo\nsenha123\nsenha123\n"
            "login demo\nerrada\ncriar proibido.txt dados",
            autenticar=False
        )

        self.assertIn("usuario ou senha incorretos", out)
        self.assertIn("sessao autenticada necessaria", out)
        self.assertFalse((self.root / "proibido.txt").exists())

    def test_34_sessao_nao_persiste(self):
        out = self.run_terminal(
            "registrar demo\nsenha123\nsenha123\nlogin demo\nsenha123",
            autenticar=False
        )

        self.assertIn("Login realizado", out)

        out = self.run_terminal(
            "quem-sou\nec MARCADOR_PRIVADO",
            autenticar=False
        )

        self.assertIn("Nenhum usuario logado", out)
        self.assertIn("sessao autenticada necessaria", out)
        self.assertNotIn("MARCADOR_PRIVADO", out)

    def test_35_ajuda_publica(self):
        out = self.run_terminal(
            "ajuda\najuda login\nquem-sou",
            autenticar=False
        )

        self.assertIn("Comandos disponiveis", out)
        self.assertIn("Sintaxe:", out)
        self.assertIn("Nenhum usuario logado", out)
        self.assertNotIn("sessao autenticada necessaria", out)


if __name__ == "__main__":
    if not EXE.is_file():
        sys.exit(f"Executavel nao encontrado: {EXE}")

    unittest.main(verbosity=2)