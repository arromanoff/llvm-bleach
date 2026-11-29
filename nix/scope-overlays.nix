{
  static = _: prev: {
    targetPackages = prev.targetPackages.pkgsStatic;
  };

  tms320 = _: _: {
    enableTMS320 = true;
  };
}
