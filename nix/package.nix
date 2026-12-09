{
  lib,
  clangStdenv,
  glibc,
}:
clangStdenv.mkDerivation rec {
  pname = "dvv";
  version = "1.0.0";

  src = lib.fileset.toSource {
    root = ../.;
    fileset = lib.fileset.gitTracked ../.;
  };
  patches = [ ];

  nativeBuildInputs = [ ];
  buildflags = [
    "build/main"
  ];
  buildInputs = [
    glibc.static
  ];

  # unpackPhase = ''
  #   runHook preUnpack
  #   runHook postUnpack
  # '';

  # patchPhase = ''
  #   runHook prePatch
  #   runHook postPatch
  # '';

  # configurePhase = ''
  #   runHook preConfigure
  #   runHook postConfigure
  # '';

  buildPhase = ''
    runHook preBuild
    make build/main
    runHook postBuild
  '';

  doCheck = false;
  # checkPhase = ''
  #   runHook preCheck
  #   runHook postCheck
  # '';

  installPhase = ''
    runHook preInstall
    install -Dm755 build/main $out/bin/dvv
    runHook postInstall
  '';

  doInstallCheck = true;
  # installCheckPhase = ''
  #   runHook preInstallCheck
  #   runHook postInstallCheck
  # '';

  meta = {
    description = "";
    homepage = "https://example.org";
    license = lib.licenses.mit;
    mainProgram = "dvv";
  };
}
