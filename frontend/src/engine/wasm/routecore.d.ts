export interface Engine {
  call(operation: string, body: string): string
}

export interface EngineModule {
  Engine: new (network: string, backdrop: string) => Engine
}

export default function createModule(options: { locateFile: () => string }): Promise<EngineModule>
