#pragma once

#include <llvm/CodeGen/CommandFlags.h>
#include <llvm/Config/llvm-config.h>
#include <llvm/IR/LLVMContext.h>
#include <llvm/IR/PassManager.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Support/CommandLine.h>
#include <llvm/Target/TargetMachine.h>

// Nixpkgs LLVM 23 and the TMS320 fork (LLVM 24) share the same lifter.
namespace bleach::llvm_compat {
#if LLVM_VERSION_MAJOR >= 24
template <class T> using RequiredPass = llvm::RequiredPassInfoMixin<T>;
template <class T> using OptionalPass = llvm::OptionalPassInfoMixin<T>;
#else
template <class T> using RequiredPass = llvm::PassInfoMixin<T>;
template <class T> using OptionalPass = llvm::PassInfoMixin<T>;
inline llvm::codegen::RegisterCodeGenFlags codegen_flags;
#endif

inline auto create_target_machine(llvm::LLVMContext &ctx,
                                  const llvm::Triple &triple) {
#if LLVM_VERSION_MAJOR >= 24
  return llvm::codegen::createTargetMachineForTriple(ctx.getLibraryOptions(),
                                                     triple);
#else
  (void)ctx;
  return llvm::codegen::createTargetMachineForTriple(triple);
#endif
}

inline void parse_options(llvm::LLVMContext &ctx, int argc, char **argv) {
#if LLVM_VERSION_MAJOR >= 24
  llvm::cl::parseCommandLineOptions(ctx.getLibraryOptions(),
                                    llvm::codegen::getToolOptions(),
                                    llvm::ArrayRef(argv, argc), "llvm-bleach");
#else
  (void)ctx;
  llvm::cl::ParseCommandLineOptions(argc, argv, "llvm-bleach");
#endif
}

inline llvm::PassBuilder pass_builder(llvm::LLVMContext &ctx) {
#if LLVM_VERSION_MAJOR >= 24
  return llvm::PassBuilder(ctx);
#else
  (void)ctx;
  return llvm::PassBuilder();
#endif
}
} // namespace bleach::llvm_compat
