declare module '@primordialomegazero/schupy-fhe-client' {
  class SchupyClient {
    constructor(host?: string, port?: number);
    put(key: string, value: number): Promise<any>;
    get(key: string, frequency?: number): Promise<any>;
    fheAdd(key1: string, key2: string): Promise<any>;
    fheMul(key1: string, key2: string): Promise<any>;
    health(): Promise<any>;
    encrypt(value: number): number;
    decrypt(encrypted: number): number;
  }
  export { SchupyClient };
}
