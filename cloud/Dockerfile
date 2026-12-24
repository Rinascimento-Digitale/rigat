FROM golang:1.24-alpine AS build
WORKDIR /src
COPY go.mod go.sum* ./
RUN go mod download
COPY . .
RUN CGO_ENABLED=0 go build -o /rigat-cloud ./cmd/rigat-cloud

FROM alpine:3.21
COPY --from=build /rigat-cloud /usr/local/bin/rigat-cloud
EXPOSE 8080
ENTRYPOINT ["/usr/local/bin/rigat-cloud"]
